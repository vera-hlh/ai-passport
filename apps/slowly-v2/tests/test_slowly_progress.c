// tests/test_slowly_progress.c —— 进度位图与“更慢/继续”语义的宿主测试。
#include "slowly_progress.h"

#include <assert.h>
#include <stdint.h>

static void test_reset_and_mark(void)
{
    slowly_progress_t p;
    slowly_progress_reset(&p);
    assert(slowly_progress_seen_count(&p, 300) == 0);
    assert(!slowly_progress_seen(&p, 0));
    assert(!slowly_progress_complete(&p, 300));

    slowly_progress_on_result(&p, 0, SLOWLY_RESULT_NEXT);
    assert(slowly_progress_seen(&p, 0));
    assert(slowly_progress_seen_count(&p, 300) == 1);

    slowly_progress_on_result(&p, 1, SLOWLY_RESULT_SLOWER);
    assert(!slowly_progress_seen(&p, 1));
    assert(slowly_progress_seen_count(&p, 300) == 1);
}

static void test_bounds(void)
{
    slowly_progress_t p;
    slowly_progress_reset(&p);

    slowly_progress_on_result(&p, 299, SLOWLY_RESULT_NEXT);
    assert(slowly_progress_seen(&p, 299));
    assert(slowly_progress_seen_count(&p, 300) == 1);

    // 越界索引必须被忽略，不能踩坏别的位。
    slowly_progress_on_result(&p, 300, SLOWLY_RESULT_NEXT);
    assert(!slowly_progress_seen(&p, 300));
    assert(slowly_progress_seen_count(&p, 300) == 1);

    // word_count 只统计前缀。
    assert(slowly_progress_seen_count(&p, 299) == 0);
    assert(!slowly_progress_complete(&p, 0));
    assert(!slowly_progress_complete(&p, 1));
}

static void test_complete(void)
{
    slowly_progress_t p;
    slowly_progress_reset(&p);
    for (uint16_t i = 0; i < 300; i++) {
        assert(!slowly_progress_complete(&p, 300));
        slowly_progress_on_result(&p, i, SLOWLY_RESULT_NEXT);
    }
    assert(slowly_progress_seen_count(&p, 300) == 300);
    assert(slowly_progress_complete(&p, 300));
    assert(slowly_progress_pick_unseen(&p, 300, 12345) == UINT16_MAX);

    slowly_progress_reset(&p);
    assert(slowly_progress_seen_count(&p, 300) == 0);
    assert(!slowly_progress_complete(&p, 300));
}

static void test_pick_unseen(void)
{
    slowly_progress_t p;
    slowly_progress_reset(&p);

    // 只有 1、5、9 未复习；rnd 依次取到它们。
    for (uint16_t i = 0; i < 10; i++) {
        if (i != 1 && i != 5 && i != 9) {
            slowly_progress_on_result(&p, i, SLOWLY_RESULT_NEXT);
        }
    }
    assert(slowly_progress_pick_unseen(&p, 10, 0) == 1);
    assert(slowly_progress_pick_unseen(&p, 10, 1) == 5);
    assert(slowly_progress_pick_unseen(&p, 10, 2) == 9);
    assert(slowly_progress_pick_unseen(&p, 10, 3) == 1);
    assert(slowly_progress_pick_unseen(&p, 10, 2 + 3 * 47) == 1);

    // 只剩 5 未复习时，无论 rnd 多少都取 5。
    slowly_progress_on_result(&p, 1, SLOWLY_RESULT_NEXT);
    slowly_progress_on_result(&p, 9, SLOWLY_RESULT_NEXT);
    assert(slowly_progress_pick_unseen(&p, 10, 0) == 5);
    assert(slowly_progress_pick_unseen(&p, 10, 99999) == 5);

    slowly_progress_on_result(&p, 5, SLOWLY_RESULT_NEXT);
    assert(slowly_progress_complete(&p, 10));
    assert(slowly_progress_pick_unseen(&p, 10, 0) == UINT16_MAX);

    // 空词表不能“完成”，也不能选词。
    assert(!slowly_progress_complete(&p, 0));
    assert(slowly_progress_pick_unseen(&p, 0, 0) == UINT16_MAX);
}

int main(void)
{
    test_reset_and_mark();
    test_bounds();
    test_complete();
    test_pick_unseen();
    return 0;
}
