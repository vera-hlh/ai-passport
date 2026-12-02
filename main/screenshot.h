// main/screenshot.h —— 最小版串口截屏：PC 发 "SHOT"，设备把整帧按块编码成文本行输出。
#pragma once

// 启动命令监听任务（从控制台 stdin 读取命令行）。
void pq_shot_init(void);
