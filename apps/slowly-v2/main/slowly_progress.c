// main/slowly_progress.c —— 见 slowly_progress.h。纯 C，无 ESP-IDF 依赖。
#include "slowly_progress.h"

#include <string.h>

static bool in_range(uint16_t index)
{
    return index < SLOWLY_MAX_WORDS;
}

void slowly_progress_reset(slowly_progress_t *p)
{
    memset(p->bits, 0, sizeof p->bits);
}

void slowly_progress_on_result(slowly_progress_t *p, uint16_t index, slowly_result_t result)
{
    if (!in_range(index) || result != SLOWLY_RESULT_NEXT) return;
    p->bits[index / 8] |= (uint8_t)(1u << (index % 8));
}

bool slowly_progress_seen(const slowly_progress_t *p, uint16_t index)
{
    if (!in_range(index)) return false;
    return (p->bits[index / 8] & (uint8_t)(1u << (index % 8))) != 0;
}

uint16_t slowly_progress_seen_count(const slowly_progress_t *p, uint16_t word_count)
{
    if (word_count > SLOWLY_MAX_WORDS) word_count = SLOWLY_MAX_WORDS;
    uint16_t count = 0;
    for (uint16_t i = 0; i < word_count; i++) {
        if (slowly_progress_seen(p, i)) count++;
    }
    return count;
}

bool slowly_progress_complete(const slowly_progress_t *p, uint16_t word_count)
{
    if (word_count == 0 || word_count > SLOWLY_MAX_WORDS) return false;
    return slowly_progress_seen_count(p, word_count) == word_count;
}

uint16_t slowly_progress_pick_unseen(const slowly_progress_t *p, uint16_t word_count,
                                     uint32_t rnd)
{
    if (word_count == 0 || word_count > SLOWLY_MAX_WORDS) return UINT16_MAX;

    uint16_t unseen = 0;
    for (uint16_t i = 0; i < word_count; i++) {
        if (!slowly_progress_seen(p, i)) unseen++;
    }
    if (unseen == 0) return UINT16_MAX;

    uint16_t target = (uint16_t)(rnd % unseen);
    for (uint16_t i = 0; i < word_count; i++) {
        if (!slowly_progress_seen(p, i)) {
            if (target == 0) return i;
            target--;
        }
    }
    return UINT16_MAX;  // 不可达：unseen 计数与实际位图不一致
}
