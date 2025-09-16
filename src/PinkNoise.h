#pragma once
#include <Arduino.h>

#define PINK_ROWS 16

struct PinkNoiseGenerator {
    unsigned long rows[PINK_ROWS];
    unsigned long counter;
};

// 初期化
void PinkNoise_init(PinkNoiseGenerator *pn);

// 値を生成（0〜1の範囲）
float PinkNoise_next(PinkNoiseGenerator *pn);
