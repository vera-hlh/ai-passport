// main/slowly_alarm.c —— 880 Hz 三短声一组，组间静默 4 秒，直到 stop() 或超时。
#include "slowly_alarm.h"

#include "bsp_audio.h"
#include "slowly_settings.h"

#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stdint.h>

#define TONE_HZ 880
#define CHUNK_MS 20
#define CHUNK_SAMPLES 320  // 20 ms @ 16 kHz
#define BEEP_MS 180
#define BEEP_GAP_MS 180
#define GROUP_GAP_MS 4000

static volatile bool s_active;
static TaskHandle_t s_task;
static uint32_t s_timeout_ms;
static void (*s_on_timeout)(void);
static int64_t s_started_us;

static bool timeout_expired(void)
{
    return s_timeout_ms > 0 &&
           esp_timer_get_time() - s_started_us >= (int64_t)s_timeout_ms * 1000;
}

static void fire_timeout(void)
{
    s_active = false;
    if (s_on_timeout) s_on_timeout();
}

// 等待 ms 毫秒，途中检查停止和超时；返回 false 表示已停止或已超时。
static bool wait_active_ms(uint32_t ms)
{
    while (ms > 0 && s_active) {
        if (timeout_expired()) {
            fire_timeout();
            return false;
        }
        const uint32_t step = ms > 10 ? 10 : ms;
        vTaskDelay(pdMS_TO_TICKS(step));
        ms -= step;
    }
    return s_active;
}

static bool play_beep(int16_t *buf, int *phase, int period)
{
    for (int c = 0; c < BEEP_MS / CHUNK_MS; c++) {
        if (!s_active) return false;
        if (timeout_expired()) {
            fire_timeout();
            return false;
        }
        for (int i = 0; i < CHUNK_SAMPLES; i++) {
            buf[i] = (*phase < period / 2) ? 9000 : -9000;
            if (++*phase >= period) *phase = 0;
        }
        (void)bsp_audio_write(buf, sizeof(int16_t) * CHUNK_SAMPLES);
    }
    return s_active;
}

static void alarm_task(void *arg)
{
    (void)arg;

    if (bsp_audio_set_format(16000, 16, 1) != ESP_OK) {
        // 没有声音也必须保留超时：否则唤醒页会永远停在屏幕上。
        while (s_active) {
            if (!wait_active_ms(100)) break;
        }
        s_task = NULL;
        vTaskDelete(NULL);
        return;
    }
    bsp_audio_set_volume(slowly_settings_volume());

    int16_t buf[CHUNK_SAMPLES];
    int phase = 0;
    const int period = 16000 / TONE_HZ;

    while (s_active) {
        for (int beep = 0; beep < 3 && s_active; beep++) {
            if (!play_beep(buf, &phase, period)) break;
            if (beep < 2) (void)wait_active_ms(BEEP_GAP_MS);
        }
        if (!s_active) break;
        (void)wait_active_ms(GROUP_GAP_MS);
    }

    s_task = NULL;
    vTaskDelete(NULL);
}

void slowly_alarm_start(uint32_t timeout_ms, void (*on_timeout)(void))
{
    if (s_task) return;
    s_active = true;
    s_timeout_ms = timeout_ms;
    s_on_timeout = on_timeout;
    s_started_us = esp_timer_get_time();
    if (xTaskCreate(alarm_task, "slowly_alarm", 6144, NULL, 4, &s_task) != pdPASS) {
        s_task = NULL;
        s_active = false;
    }
}

void slowly_alarm_stop(void)
{
    s_active = false;
}

bool slowly_alarm_running(void)
{
    return s_task != NULL;
}
