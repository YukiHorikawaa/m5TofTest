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

void BreathWave::update(float dt, PinkNoiseGenerator *pn, PinkNoiseGenerator *pnFreq) {
    timeSec += dt;

    // ランダムにターゲットノイズ更新
    if (random(0, 100) < 10) { // 2%確率
        targetAmpNoise  = (PinkNoise_next(pn) * 2.0f - 1.0f) * noiseStrength;
        targetFreqNoise = (PinkNoise_next(pnFreq) * 2.0f - 1.0f) * noiseStrength * 0.25f;
    }

    // // ノイズをスムージング
    // smoothAmpNoise  += (targetAmpNoise - smoothAmpNoise) * noiseLerpSpeed * dt;
    // smoothFreqNoise += (targetFreqNoise - smoothFreqNoise) * noiseLerpSpeed * dt;
    smoothAmpNoise  = Lerp(smoothAmpNoise,  targetAmpNoise,  noiseLerpSpeed);
    smoothFreqNoise = Lerp(smoothFreqNoise, targetFreqNoise, noiseLerpSpeed);
    // smoothAmpNoise  = Lerp(smoothAmpNoise,  targetAmpNoise,  noiseLerpSpeed * dt);
    // smoothFreqNoise = Lerp(smoothFreqNoise, targetFreqNoise, noiseLerpSpeed * dt);
}

float BreathWave::getValue01() {
    float frequency = baseFrequency + smoothFreqNoise;
    float amplitude = baseAmplitude + smoothAmpNoise;

    float sine = sinf(timeSec * frequency * 2.0f * (2.0f * 0.3333f * PI)); // -1～1
    float value01 = (sine * amplitude + 1.0f) * 0.5f;   // 0～1に正規化
    return constrain(value01, 0.0f, 1.0f);
}

bool BreathWave::append(float time, float freq, float strength, float lerp) {
    if (listSize >= MAX_SIM_DATA) {
        return false; // これ以上追加できない
    }
    timeList[listSize]            = time;
    baseFrequencyList[listSize]   = freq;
    noiseStrengthList[listSize]   = strength;
    noiseLerpSpeedList[listSize]  = lerp;
    listSize++;
    return true;
}

void BreathWave::setParameter(float freq, float strength, float lerp) {
    baseFrequency   = freq;
    noiseStrength   = strength;
    noiseLerpSpeed  = lerp;
}
