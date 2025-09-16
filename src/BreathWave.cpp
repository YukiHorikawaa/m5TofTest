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
    if (random(0, 100) < 2) { // 2%確率
        targetAmpNoise  = (PinkNoise_next(pn) * 2.0f - 1.0f) * noiseStrength;
        targetFreqNoise = (PinkNoise_next(pnFreq) * 2.0f - 1.0f) * noiseStrength * 0.25f;
    }

    // // ノイズをスムージング
    // smoothAmpNoise  += (targetAmpNoise - smoothAmpNoise) * noiseLerpSpeed * dt;
    // smoothFreqNoise += (targetFreqNoise - smoothFreqNoise) * noiseLerpSpeed * dt;
    smoothAmpNoise  = Lerp(smoothAmpNoise,  targetAmpNoise,  noiseLerpSpeed);
    smoothFreqNoise = Lerp(smoothFreqNoise, targetFreqNoise, noiseLerpSpeed);
    M5.Lcd.setCursor(0, 220);
    M5.Lcd.printf("Noise Amp %.3f Freq %.3f", smoothAmpNoise, smoothFreqNoise);
    // smoothAmpNoise  = Lerp(smoothAmpNoise,  targetAmpNoise,  noiseLerpSpeed * dt);
    // smoothFreqNoise = Lerp(smoothFreqNoise, targetFreqNoise, noiseLerpSpeed * dt);
}
float BreathWave::getValue01() {
    float frequency = baseFrequency + smoothFreqNoise;
    float amplitude = baseAmplitude + smoothAmpNoise;

    float sine = sinf(timeSec * frequency * 2.0f * PI); // -1～1
    float value01 = (sine * amplitude + 1.0f) * 0.45f;   // 正規化 (0～1相当)

    // --- 移動平均処理 ---
    // 値をバッファに追加
    valueHistory[valueIndex] = constrain(value01, 0.0f, 1.0f);
    valueIndex = (valueIndex + 1) % AVG_WINDOW;  // リングバッファ更新
    if (valueCount < AVG_WINDOW) valueCount++;

    // 平均を計算
    float sum = 0.0f;
    for (int i = 0; i < valueCount; i++) {
        sum += valueHistory[i];
    }
    return sum / valueCount;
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
