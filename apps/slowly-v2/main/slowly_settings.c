// main/slowly_settings.c —— NVS 里的少量设置。命名空间 "slowly"，键 volume / minutes。
#include "slowly_settings.h"

#include "esp_log.h"
#include "nvs.h"

static const char *TAG = "slowly_settings";

#define NVS_NS "slowly"
#define KEY_VOLUME "volume"
#define KEY_MINUTES "minutes"
#define DEFAULT_VOLUME 60
#define DEFAULT_MINUTES_INDEX 2  // 10 分钟
#define MINUTES_COUNT 5

static uint8_t s_volume = DEFAULT_VOLUME;
static uint8_t s_minutes_index = DEFAULT_MINUTES_INDEX;

void slowly_settings_init(void)
{
    nvs_handle_t h;
    const esp_err_t open_err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (open_err != ESP_OK) {
        ESP_LOGE(TAG, "打开 NVS 失败: %s", esp_err_to_name(open_err));
        return;
    }

    uint8_t value = 0;
    if (nvs_get_u8(h, KEY_VOLUME, &value) == ESP_OK) {
        s_volume = value > 100 ? 100 : value;
    }
    if (nvs_get_u8(h, KEY_MINUTES, &value) == ESP_OK && value < MINUTES_COUNT) {
        s_minutes_index = value;
    }
    nvs_close(h);

    ESP_LOGI(TAG, "加载设置: 音量=%u%% 计时档位=%u", (unsigned)s_volume,
             (unsigned)s_minutes_index);
}

uint8_t slowly_settings_volume(void)
{
    return s_volume;
}

void slowly_settings_set_volume(uint8_t percent)
{
    s_volume = percent > 100 ? 100 : percent;

    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READWRITE, &h) != ESP_OK) {
        ESP_LOGE(TAG, "保存音量: 打开 NVS 失败");
        return;
    }
    esp_err_t err = nvs_set_u8(h, KEY_VOLUME, s_volume);
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "保存音量失败: %s", esp_err_to_name(err));
    } else {
        ESP_LOGI(TAG, "保存音量=%u%%", (unsigned)s_volume);
    }
}

uint8_t slowly_settings_minutes_index(void)
{
    return s_minutes_index;
}

void slowly_settings_set_minutes_index(uint8_t index)
{
    if (index >= MINUTES_COUNT) return;
    s_minutes_index = index;

    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READWRITE, &h) != ESP_OK) {
        ESP_LOGE(TAG, "保存计时档位: 打开 NVS 失败");
        return;
    }
    esp_err_t err = nvs_set_u8(h, KEY_MINUTES, s_minutes_index);
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "保存计时档位失败: %s", esp_err_to_name(err));
    } else {
        ESP_LOGI(TAG, "保存计时档位=%u", (unsigned)s_minutes_index);
    }
}
