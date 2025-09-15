#include "BreathWave.h"

BreathWave::BreathWave(float amp, float freq, float strength, float lerp) {
    baseAmplitude   = amp;
    baseFrequency   = freq;
    noiseStrength   = strength;
    noiseLerpSpeed  = lerp;
    timeSec         = 0;
    targetAmpNoise  = 0;
    smoothAmpNoise  = 0;
    targetFreqNoise = 0;
    smoothFreqNoise = 0;
}

void BreathWave::update(float dt) {
    timeSec += dt;

    // ランダムにターゲットノイズ更新
    if (random(0, 100) < 2) { // 2%確率
        targetAmpNoise = ((float)random(-100, 101) / 100.0f) * noiseStrength;
        targetFreqNoise = ((float)random(-100, 101) / 100.0f) * noiseStrength * 0.5f;
    }

    // ノイズをスムージング
    smoothAmpNoise += (targetAmpNoise - smoothAmpNoise) * noiseLerpSpeed * dt;
    smoothFreqNoise += (targetFreqNoise - smoothFreqNoise) * noiseLerpSpeed * dt;
}

float BreathWave::getValue01() {
    float frequency = baseFrequency + smoothFreqNoise;
    float amplitude = baseAmplitude + smoothAmpNoise;

    float sine = sinf(timeSec * frequency * 2.0f * PI); // -1～1
    float value01 = (sine * amplitude + 1.0f) * 0.5f;   // 0～1に正規化
    return constrain(value01, 0.0f, 1.0f);
}
