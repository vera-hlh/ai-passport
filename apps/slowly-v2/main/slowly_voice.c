// main/slowly_voice.c —— 从 storage 分区流式播放中文释义（16 kHz IMA ADPCM）。
//
// 中文语音包与英文词包使用同一 SLWA 格式，但不链进 app；它位于
// partitions.csv 的 storage 分区（0x400000），由发布镜像单独写入。
#include "slowly_voice.h"

#include "bsp_audio.h"
#include "slowly_settings.h"
#include "slowly_audio.h"
#include "wordbank_data.h"

#include "esp_log.h"
#include "esp_partition.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stddef.h>
#include <stdint.h>

static const char *TAG = "slowly_voice";

#define PACK_MAGIC 0x41574C53u  // "SLWA" 小端
#define PACK_HEADER_BYTES 12
#define CHUNK_SAMPLES 512

static const uint8_t *s_pack;
static uint32_t s_pack_len;
static const uint8_t *s_offsets;
static const uint8_t *s_data;
static uint32_t s_data_len;
static uint16_t s_count;

static volatile uint16_t s_request = UINT16_MAX;
static TaskHandle_t s_task;

static const int32_t STEP_TABLE[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31,
    34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
    157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544,
    598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707,
    1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
    5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635,
    13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767,
};

static const int8_t INDEX_TABLE[16] = {
    -1, -1, -1, -1, 2, 4, 6, 8,
    -1, -1, -1, -1, 2, 4, 6, 8,
};

static uint32_t read_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static uint32_t word_offset(uint16_t index)
{
    return read_u32(s_offsets + (size_t)index * 4);
}

static void play_one(uint16_t index)
{
    const uint32_t start = word_offset(index);
    const uint32_t end = word_offset((uint16_t)(index + 1));
    if (start > end || end > s_data_len) {
        ESP_LOGW(TAG, "中文语音 %u 偏移非法", (unsigned)index);
        return;
    }

    if (bsp_audio_set_format(16000, 16, 1) != ESP_OK) {
        ESP_LOGW(TAG, "中文语音格式设置失败");
        return;
    }

    const uint8_t *packed = s_data + start;
    const size_t bytes = end - start;

    int32_t predictor = 0;
    int32_t step_index = 0;
    int16_t samples[CHUNK_SAMPLES];
    size_t used = 0;

    for (size_t i = 0; i < bytes; i++) {
        const uint8_t byte = packed[i];
        for (int half = 0; half < 2; half++) {
            const int code = (byte >> (4 * half)) & 0x0F;
            const int32_t step = STEP_TABLE[step_index];
            int32_t delta = step / 8 + (code & 7) * step / 4;
            if (code & 8) {
                predictor -= delta;
            } else {
                predictor += delta;
            }
            if (predictor > 32767) predictor = 32767;
            if (predictor < -32768) predictor = -32768;

            samples[used++] = (int16_t)predictor;

            step_index += INDEX_TABLE[code & 7];
            if (step_index < 0) step_index = 0;
            if (step_index > 88) step_index = 88;

            if (used == CHUNK_SAMPLES) {
                if (s_request != index) return;
                (void)bsp_audio_write(samples, used * sizeof(samples[0]));
                used = 0;
            }
        }
    }

    if (used > 0) {
        (void)bsp_audio_write(samples, used * sizeof(samples[0]));
    }
}

static void voice_task(void *arg)
{
    (void)arg;

    for (;;) {
        (void)ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        const uint16_t index = s_request;
        if (index == UINT16_MAX) continue;
        play_one(index);
        if (s_request == index) s_request = UINT16_MAX;
    }
}

bool slowly_voice_init(void)
{
    const esp_partition_t *part = esp_partition_find_first(
        ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, "storage");
    if (!part) {
        ESP_LOGW(TAG, "没有 storage 分区，中文语音关闭");
        return false;
    }

    esp_partition_mmap_handle_t handle;
    const void *mapped = NULL;
    const esp_err_t err = esp_partition_mmap(part, 0, part->size,
                                             ESP_PARTITION_MMAP_DATA,
                                             &mapped, &handle);
    if (err != ESP_OK || !mapped) {
        ESP_LOGW(TAG, "storage mmap 失败: %s", esp_err_to_name(err));
        return false;
    }

    s_pack = (const uint8_t *)mapped;
    s_pack_len = part->size;
    if (s_pack_len < PACK_HEADER_BYTES + 4 || read_u32(s_pack) != PACK_MAGIC) {
        ESP_LOGW(TAG, "storage 里没有有效中文语音包");
        return false;
    }
    const uint16_t version = (uint16_t)(s_pack[4] | (s_pack[5] << 8));
    s_count = (uint16_t)(s_pack[6] | (s_pack[7] << 8));
    if (version != 1 || s_count == 0 || s_count > 300) {
        ESP_LOGW(TAG, "中文语音包版本/数量非法: v%u n%u", (unsigned)version, (unsigned)s_count);
        return false;
    }
    if (s_count != slowly_word_count) {
        ESP_LOGW(TAG, "中文语音 %u 条，词表 %u 条", (unsigned)s_count,
                 (unsigned)slowly_word_count);
    }

    const uint32_t offsets_bytes = 4u * (s_count + 1);
    if (s_pack_len < PACK_HEADER_BYTES + offsets_bytes) {
        ESP_LOGW(TAG, "中文语音索引越界");
        return false;
    }
    s_offsets = s_pack + PACK_HEADER_BYTES;
    s_data = s_pack + PACK_HEADER_BYTES + offsets_bytes;
    s_data_len = s_pack_len - PACK_HEADER_BYTES - offsets_bytes;
    if (word_offset(0) != 0 || word_offset(s_count) > s_data_len) {
        ESP_LOGW(TAG, "中文语音偏移表非法");
        return false;
    }

    if (xTaskCreate(voice_task, "slowly_voice", 6144, NULL, 4, &s_task) != pdPASS) {
        ESP_LOGE(TAG, "中文语音任务创建失败");
        s_task = NULL;
        return false;
    }
    ESP_LOGI(TAG, "中文语音就绪: %u 条, %u 字节数据", (unsigned)s_count,
             (unsigned)s_data_len);
    return true;
}

bool slowly_voice_play(uint16_t index)
{
    if (!s_task || index >= s_count) return false;
    slowly_audio_stop();
    s_request = index;
    xTaskNotifyGive(s_task);
    return true;
}

void slowly_voice_stop(void)
{
    s_request = UINT16_MAX;
}
