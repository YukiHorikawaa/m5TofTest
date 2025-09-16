#pragma once
#include <Arduino.h>
#include "PinkNoise.h"

#include <M5Stack.h>

#define MAX_SIM_DATA 100   // 配列の最大サイズ

class BreathWave {
public:
    float baseAmplitude;
    float baseFrequency;
    float noiseStrength;
    float noiseLerpSpeed;

    float timeList[MAX_SIM_DATA];
    float baseFrequencyList[MAX_SIM_DATA];
    float noiseStrengthList[MAX_SIM_DATA];
    float noiseLerpSpeedList[MAX_SIM_DATA];

    BreathWave(float amp = 0.5f, float freq = 1.0f,
               float strength = 0.3f, float lerp = 0.5f);

    void update(float dt, PinkNoiseGenerator *pn, PinkNoiseGenerator *pnFreq);
    float getValue01();  // 出力: 0～1の範囲

    bool append(float time, float freq, float strength, float lerp);
    void setParameter(float freq, float strength, float lerp);

private:
    float timeSec;
    float targetAmpNoise;
    float smoothAmpNoise;
    float targetFreqNoise;
    float smoothFreqNoise;
    int listSize = 0;
    static const int AVG_WINDOW = 5;   // 移動平均の窓サイズ
    float valueHistory[AVG_WINDOW];    // 過去の値
    int   valueIndex = 0;              // 現在の書き込み位置
    int   valueCount = 0;              // スタックに入っている値の数（起動直後は5未満）
};

// C言語版 Lerp
static inline float Lerp(float a, float b, float t) {
    return a * (1.0f - t) + b * t;
}