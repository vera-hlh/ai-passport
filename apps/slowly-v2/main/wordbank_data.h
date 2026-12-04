// main/wordbank_data.h —— 由 tools/wordbank/gen_words_c.py 生成，请勿手改。
#pragma once

#include <stddef.h>

typedef struct {
    const char *word;
    const char *ipa;       // 裸音标，显示时由 UI 加 /.../
    const char *pos;
    const char *zh;
    const char *ipa2;      // 第二读音；只有异音同形词使用，否则为空串
    const char *pos2;      // 第二读音词性
    const char *zh2;       // 第二读音对应中文
    const char *past;      // 动词过去式；非动词为空串
    const char *pp;        // 动词过去分词；非动词为空串
    const char *example;   // 纯英文例句
} slowly_word_t;

extern const slowly_word_t slowly_words[];
extern const size_t slowly_word_count;
