/*
 * device.h - デバイスドライバヘッダファイル
 * カップラーメンタイマ用デバイスドライバ
 */

#ifndef _DEVICE_H_
#define _DEVICE_H_

/*
 * ON/OFF 状態マクロ
 */
#define ON   1   /* LEDやスイッチON状態  */
#define OFF  0   /* LEDやスイッチOFF状態 */

/*
 * 割込み初期化関数
 * TIM4 および EXTI15_10 の NVIC を設定し，グローバル割込みを許可する
 */
void init_interrupt(void);

/*
 * LED初期化関数
 * GPIOA クロック有効化，LED ピン（PA5,PA6,PA7,PA8）を出力に設定する
 */
void init_led(void);

/*
 * LED出力関数
 * led: bit0=LED1, bit1=LED2, bit2=LED3, bit3=LED4 (1=ON, 0=OFF)
 */
void set_led(unsigned char led);

/*
 * LED1 個別ON/OFF関数
 */
void set_led1_state(unsigned char state);

/*
 * LED2 個別ON/OFF関数
 */
void set_led2_state(unsigned char state);

/*
 * LED4 個別ON/OFF関数
 */
void set_led4_state(unsigned char state);

/*
 * スライドスイッチ初期化関数
 * GPIOB クロック有効化，SW ピン（PB3,PB4,PB5,PB8）を入力に設定する
 */
void init_sw(void);

/*
 * スライドスイッチレジスタ取得関数
 * 戻り値: bit0=SW1, bit1=SW2, bit2=SW3, bit3=SW4 (1=ON, 0=OFF)
 */
unsigned char get_sw(void);

/*
 * SW1 状態取得関数
 * 戻り値: ON(1)=スイッチON, OFF(0)=スイッチOFF
 */
unsigned char get_sw1_state(void);

/*
 * プッシュスイッチ初期化関数
 * GPIOA クロック有効化，PUSH ピン（PA9,PA10）を入力に設定する
 * EXTI10(PUSH1) および EXTI9(PUSH2) の割込みを設定する
 */
void init_push(void);

/*
 * プッシュスイッチレジスタ取得関数
 * 戻り値: bit0=PUSH1, bit1=PUSH2 (1=ON(押されている), 0=OFF)
 */
unsigned char get_push(void);

/*
 * Timer4 初期化関数
 * TIM4 を 1ms 周期で割込みが発生するよう設定してスタートする
 */
void init_timer4(void);

/*
 * Timer4 割込みクリア関数
 * TIM4 の更新割込みフラグ（UIF）をクリアする
 */
void clear_timer4_int(void);

#endif /* _DEVICE_H_ */
