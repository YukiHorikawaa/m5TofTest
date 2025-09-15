#ifndef SdController_h
#define SdController_h
#include <M5Stack.h> 

// csvのデータ構造
typedef struct {
    float     time;
    int     level;
} WaveParam;

class SdController{

    public:
    WaveParam waveData = {0,0};
    // "/test.csv"
    // "/sensingData_2022-10-08-10-05-12_merged.csv"
    SdController(String path);
    void init(String path);
    int readLine();
    void reLoad(String path);
    WaveParam getWave();

    private:
    File f;
    String line;          //行を一時的に記憶する変数
    int row = 0; //ヘッダーも含めた行数を記憶する変数
    double wateTimer = 0.0;
    double currentTime = 0.0;

};

#endif /* SdController_h */