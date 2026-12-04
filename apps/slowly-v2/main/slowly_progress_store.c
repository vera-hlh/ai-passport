// main/slowly_progress_store.c —— 见 slowly_progress_store.h。
#include "slowly_progress_store.h"

#include "esp_log.h"
#include "nvs.h"

#include <string.h>

static const char *TAG = "slowly_progress";
#define NVS_NS "slowly"
#define KEY_PROGRESS "progress_v2_200"

static slowly_progress_t s_progress;

void slowly_progress_store_init(void)
{
    slowly_progress_reset(&s_progress);

    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READWRITE, &h) != ESP_OK) {
        ESP_LOGE(TAG, "打开 NVS 失败，进度从 0 开始");
        return;
    }

    size_t len = sizeof s_progress.bits;
    uint8_t buf[SLOWLY_PROGRESS_BYTES];
    const esp_err_t err = nvs_get_blob(h, KEY_PROGRESS, buf, &len);
    nvs_close(h);

    if (err == ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGI(TAG, "还没有进度，从 0 开始");
    } else if (err != ESP_OK) {
        ESP_LOGE(TAG, "读取进度失败: %s", esp_err_to_name(err));
    } else if (len != sizeof s_progress.bits) {
        ESP_LOGW(TAG, "进度尺寸异常: %u，重置", (unsigned)len);
    } else {
        memcpy(s_progress.bits, buf, sizeof s_progress.bits);
        ESP_LOGI(TAG, "进度已加载");
    }
}

slowly_progress_t *slowly_progress_store_get(void)
{
    return &s_progress;
}

bool slowly_progress_store_save(void)
{
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READWRITE, &h) != ESP_OK) {
        ESP_LOGE(TAG, "保存进度: 打开 NVS 失败");
        return false;
    }
    esp_err_t err = nvs_set_blob(h, KEY_PROGRESS, s_progress.bits, sizeof s_progress.bits);
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "保存进度失败: %s", esp_err_to_name(err));
        return false;
    }
    ESP_LOGI(TAG, "进度已保存");
    return true;
}

bool slowly_progress_store_reset(void)
{
    slowly_progress_reset(&s_progress);
    return slowly_progress_store_save();
}



