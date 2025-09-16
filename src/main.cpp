#include <Arduino.h>


// ５　テストプログラム

// https://github.com/pololu/vl53l0x-arduino
// を参考にさせていただきました。

// 実行時に，測定距離2m以上（実際には1.2mを超えた付近から）の場合，8190mmが表示されますが，これは測定が失敗しているときです。

// 　　動作テスト用プログラム本体（センサは常時稼働）

// //DistanceSenSor_VL53l0xTest01.ino//

// //https://github.com/pololu/vl53l0x-arduino

#include <M5Stack.h>
#include <Wire.h>
#include <VL53L0X.h>
#include <math.h>
#include "BreathWave.h"
#include "PinkNoise.h"

// === モジュール ===
VL53L0X sensor;
BreathWave breath(1.0f, 0.1f, 0.1f, 0.2f);
PinkNoiseGenerator pn;
PinkNoiseGenerator pnFreq;

const int SDApin = 21; //SDAピン番号
const int SCLpin = 22; //SCLピン番号
// ---moter---
// ESP32 / M5Stack
// 配線: R_EN=5V, L_EN=5V, RPWM=GPIO 25, LPWM=GPIO 26 など
const int RPWM = 16;
const int LPWM = 17;
const int CH_R = 1;      // LEDCチャンネル
const int CH_L = 3;
const int FREQ = 20000;  // 20 kHz
const int RES  = 10;     // 10bit (0..1023)
// const int MAX_DUTY = 1023;
// int MAX_DUTY = 500;
int maxDuty = 500;
int MAXLEVEL = 1023;
int MAXLEVEL_SIM = 1023;
int MINLEVEL = 1023;
int MINLEVEL_SIM = 1023;
int MINLEVEL_FINAL = 0;
int MOVIEFPS = 3;
// int MINLEVEL_FINAL = 500;
// const int MAX_DUTY = (1 << RES) - 1;  // =1023
// サイン波パラメータ
const float PERIOD = 4000.0;  // 周期 [ms] （ここで動作速度を調整）
unsigned long startMillis;
// ---moter---

// ---time---

const int targetFPS = 60;
const float frameTime = 1 / targetFPS;  // 1フレームの時間 ≈16ms

unsigned long lastNow = 0;
unsigned long lastFrame = 0;
uint64_t totalFrame = 0;

// ---senorreset---
float sensorResetTime = 0;
int sensorResetTimes = 0;
const int SENSORRESETTIME = 60;

// --- sd ---
#define MAX_DATA 10000   // 配列の最大サイズ
float rateList[MAX_DATA];
int valueCount = 0;      // 実際に読み込んだ要素数
int cursol =  0;

// ---simulation ---
float simulationTime = 0;
float simulationTime_past = 0;
float simulationDuration = 0;
bool isSimulationMode = false;
int minY = 40;             // 上端
int maxY = 200;            // 下端
int centerX = 250;         // 中央X座標
int lastY = -1;            // 前回のY座標（消去用）



// 速度: 0..1023
void extend(int speed){
  ledcWrite(CH_L, 0);
  ledcWrite(CH_R, speed);
}

void retract(int speed){
  ledcWrite(CH_R, 0);
  ledcWrite(CH_L, speed);
}

void stopMotor(){
  ledcWrite(CH_R, 0);
  ledcWrite(CH_L, 0);
}

// ソフトスタート＆ソフトストップの例
void rampExtend(int target, int ms_per_step=10){
  for (int s=0; s<=target; s+=8){
    extend(s);
    delay(ms_per_step);
  }
}

void rampRetract(int target, int ms_per_step=10){
  for (int s=0; s<=target; s+=8){
    retract(s);
    delay(ms_per_step);
  }
}
// --- 速度の計算 ---
// --- バッファ ---
const int BUF_SIZE = 5;
int distBuf[BUF_SIZE];
int bufIndex = 0;
bool bufFilled = false;

float prevDistance = -1;
float velocity = 0; // 符号付き速度
// --- キャリブレーション用変数 ---
int distanceMin = 9999;
int distanceMax = 0;
bool calibrated = true;
float distansRate = 0.0f;


// 位相角を計算（距離 + 速度方向）
bool computePhase(int distance) {
  // バッファに保存
  distBuf[bufIndex] = distance;
  bufIndex = (bufIndex + 1) % BUF_SIZE;
  if (bufIndex == 0) bufFilled = true;

  // 平滑化（移動平均）
  int sum = 0;
  int n = bufFilled ? BUF_SIZE : bufIndex;
  for (int i=0; i<n; i++) sum += distBuf[i];
  float avg = (n > 0) ? (float)sum / n : distance;

  // 速度方向
  if (prevDistance >= 0) {
    velocity = avg - prevDistance;
  }
  prevDistance = avg;

  // 正規化（0..1）
  float norm = (float)(avg - distanceMin) / (distanceMax - distanceMin);
  distansRate = norm;
  if (norm < 0) norm = 0;
  if (norm > 1) norm = 1;

  // 位相角 (0..2π)
  float phi;
  if (velocity >= 0) {
    // 上昇中
    phi = norm * PI; // 0..π
    return true;
  } else {
    // 下降中
    phi = PI + (1.0 - norm) * PI; // π..2π
    return false;
  }

  return phi;
}
// --- 速度の計算 ---

void sensorReset()
{
  Wire.begin(SDApin,SCLpin); //ここをGray用に設定しないと通信に失敗する
  Wire.setClock(400000); // use 400 kHz I2C
    // while (1);
  while (!sensor.init())
  {
    M5.Lcd.println("Failed to detect and initialize sensor!");
    delay(50);//[msec]
    M5.begin();
    M5.Lcd.setCursor(0, 120);
    sensorResetTimes++;
    M5.Lcd.printf("sensorResetTimes = %d", sensorResetTimes);
  }
  sensor.setTimeout(500); //[msec]
  sensor.setMeasurementTimingBudget(50000); //測定タイミングバジェット(1回の距離測定)に許容される時間[micros]
  sensor.startContinuous();
}

// --- sd ---
void sd()
{
  M5.Lcd.println("SD CSV Read Test");

  // SDカード初期化
  while (!SD.begin()) {
    M5.Lcd.setCursor(0, 150);
    M5.Lcd.printf("faild road sd");
  }
  M5.Lcd.setCursor(0, 150);
  M5.Lcd.println("SD Card initialized.");

  // CSVファイルを開く
  File file = SD.open("/data.csv");
  if (!file) {
    M5.Lcd.setCursor(0, 150);
    M5.Lcd.println("Failed to open file!");
    while (1);
  }

  bool firstLine = true;
  // 1行ずつ読み込み
  while (file.available() && valueCount < MAX_DATA) {
    String line = file.readStringUntil('\n');  // 行を取得
    line.trim();                               // 空白/改行削除
    if (line.length() > 0) {
      if (firstLine) {
        // --- 初期値行 ---
        int firstComma  = line.indexOf(',');
        int secondComma = line.indexOf(',', firstComma + 1);
        int thirdComma  = line.indexOf(',', secondComma + 1);
        int fourthComma = line.indexOf(',', thirdComma + 1);
        int fifthComma  = line.indexOf(',', fourthComma + 1);
        int sixthComma  = line.indexOf(',', fifthComma + 1);
        int seventhComma = line.indexOf(',', sixthComma + 1);
        int eighthComma = line.indexOf(',', seventhComma + 1);


        if (firstComma > 0 && secondComma > firstComma) {
          String maxStr = line.substring(0, firstComma);
          String minStr = line.substring(firstComma + 1, secondComma);
          String fpsStr = line.substring(secondComma + 1, thirdComma);
          String MAXLEVEL_SIMStr = line.substring(thirdComma + 1, fourthComma);
          String MINLEVEL_SIMStr = line.substring(fourthComma + 1, fifthComma);
          String timeStr = line.substring(fifthComma + 1, sixthComma);
          String freqStr = line.substring(sixthComma + 1, seventhComma);
          String strengthStr = line.substring(seventhComma + 1, eighthComma);
          String lerpStr = line.substring(eighthComma + 1, line.length());
          // moter
          MAXLEVEL = maxStr.toInt();
          MINLEVEL_FINAL = minStr.toInt();
          MOVIEFPS     = fpsStr.toInt();
          // simulation
          MAXLEVEL_SIM = MAXLEVEL_SIMStr.toInt();
          MINLEVEL_SIM = MINLEVEL_SIMStr.toInt();
          // set simulation
          simulationDuration = timeStr.toFloat();
          breath.setParameter(freqStr.toFloat(), strengthStr.toFloat(), lerpStr.toFloat());
        }
        firstLine = false;  // 以降はデータ行
      } else {
        float val = line.toFloat();              // String → float
        rateList[valueCount] = val;                // 配列に格納
        valueCount++;
      }
    }
  }
  file.close();
  M5.Lcd.setCursor(0, 150);
  M5.Lcd.println("SD Done!");
}
// easeOutSine イージング関数
// x は 0.0 ～ 1.0 の範囲で渡すことを想定
float easeOutSine(float x) {
    return sinf((x * M_PI) / 2.0f);
}
void setup()
{
  M5.begin();
  // M5.Power.begin();
  M5.Lcd.setCursor(0, 80);
  M5.Lcd.print("start");
  M5.Lcd.setTextSize(2); //高さ16　26文字/行
  // sensorReset
  sensorReset();
  // sd
  sd();

  M5.Lcd.println("VL53L0X Started");
  // ---moter---
  // 有効化ピンは5V固定（配線側で対応）
  ledcSetup(CH_R, FREQ, RES);
  ledcSetup(CH_L, FREQ, RES);
  ledcAttachPin(RPWM, CH_R);
  ledcAttachPin(LPWM, CH_L);
  startMillis = millis();

  stopMotor();
  extend(500);        // 維持（中速）
  // ---moter---
  ledcWrite(CH_R, 1023);
  delay(1000);
  lastNow = millis();
  M5.Lcd.fillScreen(BLACK);
  // ---simulation---
  PinkNoise_init(&pn);
  PinkNoise_init(&pnFreq);

}
void loop()
{
  unsigned long now = millis();
  unsigned long deltaTime = now - lastNow;
  float f_now = (float)(now / 1000.0f);
  lastNow = now;
  sensorResetTime += (float)(deltaTime / 1000.0f);
  M5.Lcd.setCursor(0, 120);
  M5.Lcd.printf("now %lu", sensorResetTime);
  if (isSimulationMode)
  {
    // ----------------------------- simulation mode -----------------------------
    // BreathWave
    float dt = 0.016f; // 60fps
    breath.update(dt, &pn, &pnFreq);
    float breathRate = breath.getValue01();
    M5.Lcd.setCursor(0, 200);
    // M5.Lcd.printf("BreathWave %f", breathRate);
    // M5.Lcd.setCursor(0, 220);
    // M5.Lcd.printf("SIM MIN %d MAX %d", MINLEVEL_SIM, MAXLEVEL_SIM);
    int duty_sim = MINLEVEL_SIM + (MAXLEVEL_SIM - MINLEVEL_SIM) * breathRate;
    // int duty_sim = MINLEVEL_SIM + (MAXLEVEL_SIM - MINLEVEL_SIM) * easeOutSine(breathRate);
    if (duty_sim > 1023)
    {
      duty_sim = 1023;
    }
    if (duty_sim < 0)
    {
      duty_sim = 0;
    }
    
    ledcWrite(CH_R, duty_sim);
    simulationTime += (float)(deltaTime / 1000.0f);
    if (simulationTime >= simulationDuration)
    {
      isSimulationMode = false;
      simulationTime = 0;
      simulationTime_past = 0;  
    }
    int y = map(breathRate * 1000, 0, 1000, minY, maxY);  // mapはlongなのでスケーリング
    // 前の点を消す
    if (lastY >= 0) {
      M5.Lcd.fillCircle(centerX, lastY, 5, BLACK);
    }
    // 新しい点を描画
    M5.Lcd.fillCircle(centerX, y, 5, GREEN);
    lastY = y;
  }
  else{
    // ----------------------------- movie mode -----------------------------
    // 16msごとに実行
    if ((float)((now - lastFrame)/1000.0f) >= frameTime) {
      lastFrame = now;
      // M5.Lcd.setCursor(0, 120);
      // M5.Lcd.printf("now %f", now);
      if (sensorResetTime > SENSORRESETTIME)
      {
        // sensorReset
        sensorReset();
        sensorResetTimes++;
        sensorResetTime = 0;
        M5.Lcd.setCursor(0, 140);
        M5.Lcd.printf("RESETSENSOR %d", sensorResetTimes);
      }
      totalFrame++;
      M5.Lcd.setCursor(0, 160);
      M5.Lcd.printf("TOTALFRAME %d", totalFrame);
      if ((int)totalFrame % MOVIEFPS  == 0)
      {
        maxDuty = MINLEVEL + (MAXLEVEL - MINLEVEL) * easeOutSine(rateList[cursol]);
        cursol++;
        if(cursol >= valueCount)
        {
          cursol = 0;
          isSimulationMode = true;
        }
        M5.Lcd.setCursor(0, 180);
        M5.Lcd.printf("csv index %d", cursol);
      }
      
    }else{
      return;
    }
    // 起動時は回転が安定しないので、ある程度速い速度から落としていく
    MINLEVEL -= 0.5f;
    if(MINLEVEL < MINLEVEL_FINAL)
    {
      MINLEVEL = MINLEVEL_FINAL;
    }
    int distance = sensor.readRangeContinuousMillimeters();
    if (sensor.timeoutOccurred()) {
      M5.Lcd.setCursor(0, 80);
      M5.Lcd.print("TIMEOUT");
    } else {
      M5.Lcd.setCursor(0, 80);
      M5.Lcd.print("        ");
    }

    // --- 最大値/最小値の記録 ---
    if (distance > 100 && distance < 300) {  // 有効値のみ
      if (distance < distanceMin) distanceMin = distance;
      if (distance > distanceMax) distanceMax = distance;
    }

    // キャリブレーション完了判定（ある程度差が取れたら）
    if (!calibrated && (distanceMax - distanceMin > 100)) {
      calibrated = true;
      M5.Lcd.setCursor(0, 120);
      M5.Lcd.printf("Calib OK: min=%d, max=%d\n", distanceMin, distanceMax);
    }

    // --- サイン波PWM ---
    unsigned long t = millis() - startMillis;
    float theta = 2.0 * PI * (t % (unsigned long)PERIOD) / PERIOD;
    float s = sin(theta); // -1 .. +1

    // // --- 位相角の算出（距離ベース）---
    // float phi = 0.0;
    // float norm = 0.0;
    // if (calibrated) {
    //   norm = (float)(distance - distanceMin) / (distanceMax - distanceMin); // 0..1
    //   if (norm < 0) norm = 0;
    //   if (norm > 1) norm = 1;
    //   phi = norm * PI;  // 0 (下) → π (上)
    // }

    // --- 補正係数の計算 ---
    float coef = 1.0;
    // 速度方向の算出
    int phi = computePhase(distance);
    if (calibrated) {
      if (phi) {
        // 上昇時 → トルク不足なので強め (例: 1.2倍)
        coef = 1.4;
        coef = coef - distansRate * distansRate * distansRate * 0.95f;
      } else {
        // 下降時 → 重力で加速するので弱め (例: 0.8倍)
        coef = 0.55;
        coef = coef - distansRate * distansRate * 0.27f;
        // 位相に応じてさらに調整しても良い（例: cos(phi)など）
        coef = coef + (1 - distansRate) * (1 - distansRate) * (1 - distansRate) * 0.7f;
        // ledcWrite(CH_L, MAX_DUTY * coef * 0.5);
      }
    }

    // --- 出力PWM ---
    int duty = maxDuty * coef;
    // int duty = (int)(fabs(s) * maxDuty * coef);
    if (duty > MAXLEVEL) duty = maxDuty;

    // if (s >= 0) {
    //   ledcWrite(CH_R, duty);
    //   ledcWrite(CH_L, 0);
    // } else {
    //   ledcWrite(CH_R, 0);
    //   ledcWrite(CH_L, duty);
    // }
    ledcWrite(CH_R, duty);

    // --- 表示 ---
    M5.Lcd.setCursor(0, 30);
    M5.Lcd.printf("distance[mm]: %5d  phi: %d coef:%.2f duty:%4d\n", distance, phi, coef, duty);

  }

  M5.Lcd.setCursor(0, 90);
  M5.Lcd.printf("sd data num %d", valueCount);
  // delay(1);  // 更新周期

}