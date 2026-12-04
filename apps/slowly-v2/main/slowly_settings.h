// main/slowly_settings.h —— 少量用户设置（目前只有音量），存 NVS。
#pragma once

#include <stdbool.h>
#include <stdint.h>

// 读取已保存的音量；无记录时返回默认值。需在 nvs_flash_init() 之后调用。
void slowly_settings_init(void);

uint8_t slowly_settings_volume(void);

// 限制到 0..100 并写入 NVS；写入失败只记录，不影响本次使用。
void slowly_settings_set_volume(uint8_t percent);

// 计时页的档位索引（0..4 对应 1/5/10/15/20 分钟），也存 NVS。
uint8_t slowly_settings_minutes_index(void);
void slowly_settings_set_minutes_index(uint8_t index);
