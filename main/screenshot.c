// main/screenshot.c —— 最小版串口截屏。
//
// 为什么用文本：控制台会把 "\n" 改写成 "\r\n"，直接吐二进制会被破坏。
// 所以每块像素做 base64，按行输出；PC 端解码后拼帧，并用 CRC32 校验每块。
//
// 协议（一行一条，全部以 LF 结尾）：
//   PC → 设备:   SHOT
//   设备 → PC:   SHOT1 <width> <height> RGB565
//                T <x> <y> <w> <h> <bytes> <crc32>
//                D <chunk-index> <base64>
//                ...
//                SHOT1-END <tiles>
//
// 钩子 bsp_display_capture_hook() 由 BSP 在每次 flush 前调用，拿到的是已做圆角遮罩、
// 尚未做字节交换的 RGB565（小端）。
#include "screenshot.h"
#include "sdkconfig.h"

#if CONFIG_PQ_SCREENSHOT

#include "bsp_display.h"
#include "bsp_pins.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/usb_serial_jtag.h"
#include "lvgl.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *TAG = "pq_shot";

#define TILE_CHUNK 768   // 每行 base64 对应的原始字节数（编码后 1024 字符）

static volatile bool s_capture;
static bool s_header_sent;
static int s_tiles;

static uint32_t crc32_of(const uint8_t *data, size_t len)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; bit++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)(-(int32_t)(crc & 1u)));
        }
    }
    return crc ^ 0xFFFFFFFFu;
}

static void emit_base64(const uint8_t *data, size_t len, int *seq)
{
    static const char table[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    for (size_t off = 0; off < len; off += TILE_CHUNK) {
        const size_t n = (len - off < TILE_CHUNK) ? len - off : TILE_CHUNK;
        printf("D %d ", (*seq)++);
        for (size_t i = 0; i < n; i += 3) {
            const uint32_t v = ((uint32_t)data[off + i] << 16) |
                               ((i + 1 < n ? (uint32_t)data[off + i + 1] : 0u) << 8) |
                               (i + 2 < n ? (uint32_t)data[off + i + 2] : 0u);
            putchar(table[(v >> 18) & 0x3F]);
            putchar(table[(v >> 12) & 0x3F]);
            putchar(i + 1 < n ? table[(v >> 6) & 0x3F] : '=');
            putchar(i + 2 < n ? table[v & 0x3F] : '=');
        }
        putchar('\n');
    }
}

void bsp_display_capture_hook(const lv_area_t *area, const uint16_t *pixels,
                              uint32_t stride_bytes);
void bsp_display_capture_hook(const lv_area_t *area, const uint16_t *pixels,
                              uint32_t stride_bytes)
{
    if (!s_capture || !area || !pixels) return;

    const int32_t w = lv_area_get_width(area);
    const int32_t h = lv_area_get_height(area);
    if (w <= 0 || h <= 0) return;

    const size_t bytes = (size_t)w * (size_t)h * 2u;
    uint8_t *packed = malloc(bytes);
    if (!packed) {
        ESP_LOGE(TAG, "截屏缓冲分配失败 (%u 字节)", (unsigned)bytes);
        s_capture = false;
        return;
    }
    for (int32_t y = 0; y < h; y++) {
        memcpy(packed + (size_t)y * (size_t)w * 2u,
               (const uint8_t *)pixels + (size_t)y * stride_bytes,
               (size_t)w * 2u);
    }

    if (!s_header_sent) {
        printf("\nSHOT1 %d %d RGB565\n", BSP_LCD_W, BSP_LCD_H);
        s_header_sent = true;
    }

    const uint32_t crc = crc32_of(packed, bytes);
    printf("T %d %d %d %d %u %u\n", (int)area->x1, (int)area->y1, (int)w, (int)h,
           (unsigned)bytes, (unsigned)crc);
    int seq = 0;
    emit_base64(packed, bytes, &seq);
    free(packed);
    s_tiles++;

    if (area->y2 >= BSP_LCD_H - 1) {
        printf("SHOT1-END %d\n", s_tiles);
        fflush(stdout);
        s_capture = false;
        esp_log_level_set("*", ESP_LOG_INFO);
        ESP_LOGI(TAG, "截屏完成: %d 块", s_tiles);
    }
}

static void cmd_task(void *arg)
{
    (void)arg;
    // 控制台可能已经装好 USB Serial JTAG 驱动；装不上就复用它的读接口。
    usb_serial_jtag_driver_config_t cfg = {
        .rx_buffer_size = 256,
        .tx_buffer_size = 256,
    };
    const esp_err_t installed = usb_serial_jtag_driver_install(&cfg);
    ESP_LOGI(TAG, "USB Serial JTAG 驱动: %s", esp_err_to_name(installed));

    char line[32];
    size_t len = 0;
    for (;;) {
        uint8_t byte = 0;
        const int got = usb_serial_jtag_read_bytes(&byte, 1, pdMS_TO_TICKS(100));
        if (got == 1) {
            if (byte == '\n' || byte == '\r') {
                line[len] = 0;
                len = 0;
                if (strncmp(line, "SHOT", 4) == 0) {
                    if (!s_capture) {
                        esp_log_level_set("*", ESP_LOG_NONE);
                        s_header_sent = false;
                        s_tiles = 0;
                        s_capture = true;
                        if (bsp_lvgl_lock(500)) {
                            lv_obj_invalidate(lv_screen_active());
                            bsp_lvgl_unlock();
                        } else {
                            s_capture = false;
                            esp_log_level_set("*", ESP_LOG_INFO);
                        }
                    }
                }
            } else if (len + 1 < sizeof line) {
                line[len++] = (char)byte;
            }
        }
    }
}
void pq_shot_init(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    xTaskCreate(cmd_task, "pq_shot", 4096, NULL, 3, NULL);
    ESP_LOGI(TAG, "串口截屏就绪：发送 SHOT 抓取当前画面");
}

#endif  // CONFIG_PQ_SCREENSHOT
