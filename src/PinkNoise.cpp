#include "PinkNoise.h"

// 初期化
void PinkNoise_init(PinkNoiseGenerator *pn) {
    pn->counter = 0;
    for (int i = 0; i < PINK_ROWS; i++) {
#if defined(ESP32)
        pn->rows[i] = (unsigned long)esp_random(); // ESP32
#else
        pn->rows[i] = random(0, 0x7FFFFFFF);       // Arduino系
#endif
    }
}

// 値を生成（0〜1の範囲）
float PinkNoise_next(PinkNoiseGenerator *pn) {
    int i = 0;
    unsigned long n = pn->counter++;
    while ((n & 1) == 1) {
        n >>= 1;
        i++;
    }
    if (i < PINK_ROWS) {
#if defined(ESP32)
        pn->rows[i] = (unsigned long)esp_random()/5.0f;
#else
        pn->rows[i] = random(0, 0x7FFFFFFF)/5.0f;
#endif
    }

    unsigned long long sum = 0;
    for (int j = 0; j < PINK_ROWS; j++) {
        sum += pn->rows[j];
    }

    // 正規化して 0.0～1.0 の範囲にする
    return (float)(sum / (double)PINK_ROWS) / (double)0x7FFFFFFF;
}
