// main/slowly_progress.h —— 学习进度的纯逻辑：300 bit 位图、结果语义、随机取未复习。
//
// 不依赖 ESP-IDF / LVGL，宿主可测。NVS 持久化只负责把 bits 原样存成 blob。
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define SLOWLY_MAX_WORDS 300
#define SLOWLY_PROGRESS_BYTES ((SLOWLY_MAX_WORDS + 7) / 8)

// 反馈页的两个动作。只有 NEXT 表示“过了”，SLOWER 不计进度。
typedef enum {
    SLOWLY_RESULT_SLOWER = 0,
    SLOWLY_RESULT_NEXT = 1,
} slowly_result_t;

typedef struct {
    uint8_t bits[SLOWLY_PROGRESS_BYTES];
} slowly_progress_t;

void slowly_progress_reset(slowly_progress_t *p);

// 记录反馈页的选择：NEXT 置位，SLOWER 不置位；index 越界时忽略。
void slowly_progress_on_result(slowly_progress_t *p, uint16_t index, slowly_result_t result);

bool slowly_progress_seen(const slowly_progress_t *p, uint16_t index);

// 只统计前 word_count 个词；word_count 会被限制在 SLOWLY_MAX_WORDS。
uint16_t slowly_progress_seen_count(const slowly_progress_t *p, uint16_t word_count);
bool slowly_progress_complete(const slowly_progress_t *p, uint16_t word_count);

// 从“未复习”里等概率取一个；全部复习完或 word_count 为 0 时返回 UINT16_MAX。
uint16_t slowly_progress_pick_unseen(const slowly_progress_t *p, uint16_t word_count,
                                      uint32_t rnd);
