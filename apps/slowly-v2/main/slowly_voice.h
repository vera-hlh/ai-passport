// main/slowly_voice.h —— 从 storage 分区播放中文释义语音。
#pragma once

#include <stdbool.h>
#include <stdint.h>

// 映射 storage、校验 SLWA 包并创建播放任务。没有有效包时返回 false，不影响英文发音。
bool slowly_voice_init(void);

// 请求播放第 index 条中文语音；非阻塞，并停掉正在播的英文发音。失败返回 false。
bool slowly_voice_play(uint16_t index);

// 停止当前中文语音（最多等到当前 32 ms 解码块结束）。
void slowly_voice_stop(void);
