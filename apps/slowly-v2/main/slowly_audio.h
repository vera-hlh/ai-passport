// main/slowly_audio.h —— 单词发音：从内嵌 ADPCM 资源包取词，解码后交给 BSP 播放。
#pragma once

#include <stdbool.h>
#include <stdint.h>

// 校验内嵌资源包并创建播放任务。应在 bsp_audio_init() 之后调用。
bool slowly_audio_init(void);

// 请求播放第 index 个词。非阻塞；播放任务会打断上一段，并停掉正在播的中文语音。
bool slowly_audio_play(uint16_t index);

// 停止当前英文播放（最多等到当前 32 ms 解码块结束）。
void slowly_audio_stop(void);

// 立即把音量应用到已打开的 codec；同时由设置页调用以保存后试听。
void slowly_audio_set_volume(uint8_t percent);
