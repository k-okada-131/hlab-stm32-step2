# CLAUDE.md

このファイルはSTM32を用いたカップラーメンタイマの作成に関する仕様書です．

## 概要
- タイマを起動してから，設定した時間が経過したことを知らせる．
- 設定時間は30秒刻みで設定できる．

## スイッチとLEDの使い方
- LED1：電源がONであること（プログラムが動いていること）を表示
- LED2：PUSH1が押されたことを表示
- LED4：タイマが動いていることを表示
- SW1：タイマを起動・停止
- PUSH1：設定時間を30秒延長

## 外部仕様
- 電源がONの間（プログラムが動いている間），LED1の点灯・消灯を1秒間隔で繰り返す．
- SW1がONになると設定時間を30秒にして，タイマを起動する．
- SW1がOFFになると，タイマを停止する．
- タイマが動いている間にPUSH1がONになると，ONの間LED2を点灯させ，設定時間を30秒延長する．
- タイマが動いている間は，10秒間隔で，LED4を2回点滅させる．LED4の2回点滅は，点灯・消灯を0.25秒間隔で2回繰り返すことで行う．
- 設定時間が経過すると，LED4を15秒間点滅させた後，消灯する．LED4の点滅は，点灯・消灯を0.25秒間隔で繰り返すことで行う．

![](blink_ex.png)

## マイコンの情報
Datasheet-STM32F401cb.pdfとReference-Manual-RM0368-STM32F401xbc.pdfを参照すること

## 接続したボードの情報
### LED点灯回路
- ブレッドボード上でプルアップされている
- GPIOに接続
    - LED1 : PA8 : port Aのビット8
    - LED2 : PA7 : port Aのビット7
    - LED3 : PA6 : port Aのビット6
    - LED4 : PA5 : port Aのビット5

### スライドスイッチ回路
- ブレッドボード上でプルアップされている
- GPIOに接続
    - SW1 : PB8 : port Bのビット6
    - SW2 : PB5 : port Bのビット5
    - SW3 : PB4 : port Bのビット4
    - SW4 : PB3 : port Bのビット3

### プッシュスイッチ回路
- コンデンサによるチャタリング除去回路
- ブレッドボード上でプルアップされている
- GPIOに接続
    - PUSH1 : PA10 : port Aのビット10
    - PUSH2 : PA9  : port Aのビット9 
- 割込み入力
    - PA10 : 外部割り込みEXTI10に接続 : ベクタテーブルはEXT15_10
    - PA9   : 外部割込みEXTI9に接続	：ベクタテーブルはEXT9_5

## デバイスドライバの汎用関数
- 割込み初期化関数
- LED初期化関数
- LED出力関数
- スライドスイッチ初期化関数
- スライドスイッチレジスタ取得関数
- プッシュスイッチ初期化関数
- プッシュスイッチレジスタ取得関数
- Timer4初期化関数
- Timer4割込みクリア関数

## カップラーメンタイマプログラム cup_timer
- カップラーメンタイマの仕様を実現するためのプログラムを作成する．

## 6つのステップに分けて順に進める

### Step1：デバイスドライバの作成
- LED, スイッチ（スライド，プッシュ）, タイマの操作関数を作成
    - LED, スライドスイッチ，プッシュスイッチ
        - ポーリングプログラムの初期化関数と操作関数を流用
        - LED1,2,4を個別にON,OFFする関数を追加
        ```
        void set_led1_state(unsigned char state)
        ```
    - SW1,PUSH1の状態を個別に読み込む関数を追加
    ```
    unsigned char get_sw1_state(void)
    ```
    - ON,OFF状態を示すマクロを定義
    ```
    #define ON              1     /* LEDやスイッチON状態    */
    #define OFF             0     /* LEDやスイッチOFF状態   */
    ```
- タイマ
    - 初期設定後，スタートさせ周期的に割込みハンドラを実行する
    - 1msecでタイムアウトするようにカウント値を変更する
        - タイマ割込みプログラムでは1secで設定

### Step2：タイマによる基本時間（0.25秒）の作成
- グローバル変数
    - 1msec毎にインクリメントする変数（BaseTime）を用意
- タイマ割込みハンドラ
    - 1msec周期で実行され，BaseTimeをインクリメント
- メイン関数
    - BaseTimeを用いて250msec周期の処理を実現
        - 各ハードウェアの初期化と割込みの許可
        - 無限ループ内でBaseTimeをチェックする

### Step3：メイン関数でのLED1の1秒間隔の点灯の実現
- 250msec周期を用いて1秒毎の処理を実現
    - 4回の実行で1秒
- 1秒毎の処理
    - LED1の状態を反転させる
- メイン関数内のローカル変数
    - LED1の点灯状態を保持する変数（led1）
    - 1秒を生成するための変数（sec）

### Step4：スイッチプロセスの作成
- イベントの定義とビット割り当て
    - 開始          :  EVT_TIMER_START	0x01
    - 停止          :  EVT_TIMER_STOP	0x02
    - 時間アップ    :  EVT_TIMER_COUNT	0x04
- グローバル変数
    - スイッチの状態を保持するための変数（Sw1,Push1）
    - イベント通知用変数（Event）
- スイッチプロセス
    - SW1,PUSH1の変化をチェックし，イベント通知用変数をセットする
    - PUSH1の状態に応じて，LED2を点灯・消灯させる

### Step5：タイマプロセスの状態遷移判定と各状態の大枠作成とLED4の点灯の実現
- タイマプロセスの状態を示す列挙型（TIMER_MODE）
    - 計時終了    	:  STOP_TIMER_MODE
    - 計時中        :  ACT_TIMER_MODE
    - タイムアウト  :  TIMEOUT_MODE
    ```
    enum TIMER_MODE {
        STOP_TIMER_MODE,   /* 計時終了モード        */
        ACT_TIMER_MODE,     /* 計時中モード            */
        TIMEOUT_MODE          /* タイムアウトモード */
    };
    ```
- タイマプロセスのローカル変数（static変数）
    - タイムアウト時間を保持する変数（max_time）
    - 現在の計時時間を保持する変数（current_time）
    - カップラーメンタイマのモードを保持する変数（timer_mode）
    - LED4のタイミング生成用変数（alarm）
    - LED4の点灯状態を保持する変数（led4）
    ```
    static unsigned int max_time;
    static unsigned int current_time;
    static unsigned char timer_mode = STOP_TIMER_MODE;  	
    static unsigned char alarm = 0;	
    static unsigned char led4 = OFF;
    ```
- 各定数をマクロで定義する
    - タイムアウト時間の初期値
    - 時間アップ（延長）単位
    - タイムアウト時のLED4の点滅時間
    - カップラーメンタイマ動作通知のためのLED4点滅のインターバル
    - カップラーメンタイマ動作通知のためのLED4点滅の点滅時間
    ```
    #define INIT_TIME       30  /* スタート時のタイムアウト時間 */
    #define TIME_UNIT       30  /* 時間アップ単位 */
    #define TIMEOUT_BLINK   15  /* タイムアウト時の点滅時間 */
    #define ACT_INTERVAL    10  /* タイマ動作通知LEDのインターバル */
    #define ACT_ON_TIME     1   /* タイマ動作通知LEDの点灯時間 */
    ```

### Step6：タイマプロセスの状態遷移判定と各状態の詳細
- 状態遷移判定での処理
    - 開始
        - current_time を0で初期化
        - max_time を設定し30秒でタイムアウトするよう設定
    - 停止
        - alarm を0にしてLED4の点灯を停止
    - 時間アップ
        - 計時中モードであれば max_time を30秒延長
- 各状態（モード）での処理
    - 計時中モード
        - タイムアウトしていればモードをタイムアウトモードに移行させる
        - 10秒間隔のLED4の点灯が必要かチェックし，必要ならLED4を点灯させるため alarm を設定する
    - タイムアウトモード
        - 15秒経過したらLED4の点灯を停止し，計時終了モードに移行する
    - 計時終了モード
        - 特になし


## アーキテクチャ

### ディレクトリ構成
- [cup_timer/](cup_timer/) — アプリケーションプロジェクト
- [common/](common/) — STM32F4共通ハードウェアライブラリ

### 主要ファイル
| ファイル | 役割 |
|----------|------|
| [cup_timer/cup_timer.c](cup_timer/cup_timer.c) | メイン関数など |
| [cup_timer/device.c](cup_timer/device.c) | デバイスドライバ |
| [cup_timer/device.h](cup_timer/device.h) | 上記のヘッダファイル |
| [cup_timer/Makefile](cup_timer/Makefile) | メイクファイル（`common/Makefile.common` をインクルード） |

### 共通ファイル
| ファイル | 役割 |
|----------|------|
| [common/Makefile.common](common/Makefile.common) | GCC共通ビルドルール |
| [common/sys_defs.h](common/sys_defs.h) | システム定数（クロック・ボード・RAMサイズ） |
| [common/cmsis_f4.h](common/cmsis_f4.h) | Cortex-M4用定義 |
| [common/sil.h](common/sil.h) | デバイスアクセス関数群 |
| [common/startup_stm32f4xx.S](common/startup_stm32f4xx.S) | スタートアップファイル |
| [common/stm32f4xx.c](common/stm32f4xx.c) | ハードウェア初期化等 |
| [common/stm32f4xx.h](common/stm32f4xx.h) | 上記のヘッダファイル |
| [common/sys_defs.h](common/sys_defs.h) | システム定義 |
| [common/Makefile.common](common/Makefile.common) | メイクファイルの共通部 |
| [common/stm32F4_rom.ld](common/stm32F4_rom.ld) | リンカスクリプト |

## 開発規則
- 命名規則はsnake_caseを用いること
- 既存のコードの修正は行わず，追記によってコードを記述すること
- コードの作成後，commitまで行うこと