// main/slowly_alarm.h —— 唤醒后的闹钟：循环响铃，任意键停止。
#pragma once

#include <stdbool.h>
#include <stdint.h>

// 开始循环响铃。timeout_ms > 0 时，超过该时长会自动停铃并调用 on_timeout
// （在闹铃任务上下文执行，允许阻塞，例如直接进入深睡）。
void slowly_alarm_start(uint32_t timeout_ms, void (*on_timeout)(void));
void slowly_alarm_stop(void);
bool slowly_alarm_running(void);
