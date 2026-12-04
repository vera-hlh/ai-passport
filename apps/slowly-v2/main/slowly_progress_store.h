// main/slowly_progress_store.h —— 300 bit 学习进度的 NVS 持久化。
#pragma once

#include "slowly_progress.h"

#include <stdbool.h>

// 从 NVS 载入（缺失或尺寸不符时清零重建）。
void slowly_progress_store_init(void);

// 可直接读写的进程内进度。
slowly_progress_t *slowly_progress_store_get(void);

// 提交到 NVS。
bool slowly_progress_store_save(void);

// 清零并提交。
bool slowly_progress_store_reset(void);
