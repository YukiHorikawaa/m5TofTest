#pragma once
#include <Arduino.h>

class BreathWave {
public:
    float baseAmplitude;
    float baseFrequency;
    float noiseStrength;
    float noiseLerpSpeed;

    BreathWave(float amp = 0.5f, float freq = 1.0f, float strength = 0.3f, float lerp = 0.5f);

    void update(float dt);
    float getValue01();  // 出力: 0～1の範囲

private:
    float timeSec;
    float targetAmpNoise;
    float smoothAmpNoise;
    float targetFreqNoise;
    float smoothFreqNoise;
};
