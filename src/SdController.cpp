#include "SdController.h"

SdController::SdController(String path){
    init(path);
}   

void SdController::init(String path){
    M5.begin(); //もろもろ初期化する

    if (!SD.begin()) // SDカードと通信できるか確認
    {
        M5.Lcd.println("no sdcard"); //通信できなければエラーを表示
        while (1)
        ;
    }
    f = SD.open(path, FILE_READ);
}

int SdController::readLine(){
    currentTime = micros();
    //読み込めなければ直ぐreturn
    if(!f.available()) return 0;
    if(currentTime - wateTimer < 500000) return 1;

    //以下読み込み
    char ch;
    while(ch !=  '\n'){
        ch = f.read(); //データを1byteずつ読み取り
        line += String(ch); // 1byteずつ繋げていく
    }
    // M5.Lcd.print(line); //行全体を画面に表示
    line.trim();        //行に含まれる不要な空白を取り除く
    int column = 0;    //行に含まれる要素番号カウントする変数
    int num_end = 0;   //要素の終わりの列番号を記憶する変数
    int num_start = 0; //要素の始まりの列番号を記憶する変数

    while (num_end != -1) //範囲内に','がなくなるまで繰り返し
    {
        num_end = line.indexOf(',', num_start); // num_strから','がないか確認。あれば列番号をnum_endに記憶
        // M5.Lcd.print('[' + String(num_end) + ']');//正しく認識できているか確認用
        String part = line.substring(num_start, num_end); //','で区切られた要素を行から切り出す
        // 時間/レベル
        if (column == 0) //行の最初の要素   
        {
            waveData.time = part.toFloat();
        }
        else if (column == 1) //行の2番目の要素
        {
            waveData.level = part.toInt();
        }
        num_start = num_end + 1; //','分で1を足して、次の要素を区切る','を探し始めるスタート地点を代入
        column++;                //要素数に1を加算
    }
    line = "\0";    //変数を初期化
    row++; //行数に1を加算
    // M5.Lcd.println("Time:"+String(waveData.time)+"Level:"+String(waveData.level)); //通信できなければエラーを表示
    wateTimer = currentTime;
    return 2;
// readChar
// part.toCharArray(characters[row], num_end + 1 - num_start); //配列の"ヘッダーを除いた行数"番目にデータをchar型に変換して代入
}

void SdController::reLoad(String path){
    f.close();                    //ファイルを閉じる
    init(path);
}

WaveParam SdController::getWave(){
    return waveData;
}

