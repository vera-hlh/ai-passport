#!/usr/bin/env python3
"""IMA ADPCM（4 bit）最小实现：16 kHz 单词音频用，4:1 压缩。

样本按低半字节在前打包；编码器与解码器的预测器、步长索引必须严格同步。
这是宿主工具，设备端会有一份等价的 C 解码器，两边用同一组测试向量对齐。
"""

from __future__ import annotations

import numpy as np

STEP_TABLE = np.array([
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31,
    34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
    157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544,
    598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707,
    1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
    5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635,
    13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767,
], dtype=np.int32)

INDEX_TABLE = np.array([-1, -1, -1, -1, 2, 4, 6, 8,
                        -1, -1, -1, -1, 2, 4, 6, 8], dtype=np.int32)


def encode(samples: np.ndarray) -> bytes:
    """输入 int16 序列，返回每字节两个样本（低半字节在前）。"""
    samples = np.asarray(samples, dtype=np.int32)
    out = bytearray()
    predictor = 0
    index = 0

    for i in range(0, len(samples), 2):
        byte = 0
        for half in range(2):
            if i + half >= len(samples):
                code = 0
            else:
                step = STEP_TABLE[index]
                diff = int(samples[i + half]) - predictor
                sign = 8 if diff < 0 else 0
                diff = abs(diff)
                code = min(7, (diff * 4) // step)
                if sign:
                    code |= 8

                # 与解码器完全一致的预测更新
                step = STEP_TABLE[index]
                delta = step // 8 + (code & 7) * step // 4
                if code & 8:
                    predictor -= delta
                else:
                    predictor += delta
                predictor = max(-32768, min(32767, predictor))
                index += INDEX_TABLE[code & 7]
                index = max(0, min(88, index))
            byte |= (code & 0x0F) << (4 * half)
        out.append(byte)
    return bytes(out)


def decode(data: bytes, sample_count: int) -> np.ndarray:
    out = np.empty(sample_count, dtype=np.int16)
    predictor = 0
    index = 0
    pos = 0

    for byte in data:
        for half in range(2):
            code = (byte >> (4 * half)) & 0x0F
            step = STEP_TABLE[index]
            delta = step // 8 + (code & 7) * step // 4
            if code & 8:
                predictor -= delta
            else:
                predictor += delta
            predictor = max(-32768, min(32767, predictor))
            if pos < sample_count:
                out[pos] = predictor
            pos += 1
            index += INDEX_TABLE[code & 7]
            index = max(0, min(88, index))
    return out


def snr_db(original: np.ndarray, reconstructed: np.ndarray) -> float:
    a = np.asarray(original, dtype=np.float64)
    b = np.asarray(reconstructed, dtype=np.float64)
    noise = a - b
    signal_power = float(np.sum(a * a))
    noise_power = float(np.sum(noise * noise))
    if noise_power == 0:
        return float("inf")
    return 10.0 * np.log10(signal_power / noise_power)
