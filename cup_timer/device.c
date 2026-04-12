/*
 * device.c - デバイスドライバ実装
 * カップラーメンタイマ用デバイスドライバ
 *
 * ハードウェア接続（STM32F401 Nucleo, BOARDNO=3）:
 *   LED1 : PA8  (アクティブLow, 外部プルアップ)
 *   LED2 : PA7  (アクティブLow, 外部プルアップ)
 *   LED3 : PA6  (アクティブLow, 外部プルアップ)
 *   LED4 : PA5  (アクティブLow, 外部プルアップ)
 *   SW1  : PB8  (アクティブLow, 外部プルアップ)
 *   SW2  : PB5  (アクティブLow, 外部プルアップ)
 *   SW3  : PB4  (アクティブLow, 外部プルアップ)
 *   SW4  : PB3  (アクティブLow, 外部プルアップ)
 *   PUSH1: PA10 (アクティブLow, 外部プルアップ+コンデンサ, EXTI10)
 *   PUSH2: PA9  (アクティブLow, 外部プルアップ+コンデンサ, EXTI9)
 */

#include "sys_defs.h"
#include "device.h"

/* 32ビットレジスタアクセスマクロ */
#define REG(addr)  (*(volatile unsigned long *)(addr))

/* 16ビットレジスタアクセスマクロ */
#define REG16(addr) (*(volatile unsigned short *)(addr))

/*
 * ピン番号定義
 */
/* LED ピン（Port A） */
#define LED1_PIN   8    /* PA8 */
#define LED2_PIN   7    /* PA7 */
#define LED3_PIN   6    /* PA6 */
#define LED4_PIN   5    /* PA5 */

/* スライドスイッチピン（Port B） */
#define SW1_PIN    8    /* PB8 */
#define SW2_PIN    5    /* PB5 */
#define SW3_PIN    4    /* PB4 */
#define SW4_PIN    3    /* PB3 */

/* プッシュスイッチピン（Port A） */
#define PUSH1_PIN  10   /* PA10, EXTI10 */
#define PUSH2_PIN  9    /* PA9,  EXTI9  */

/*
 * Timer4 設定値
 * TIM4 クロック = 84MHz (2 × PCLK1 = 2 × 42MHz, APB1 prescaler = DIV2)
 * PSC = 83  : カウンタクロック = 84MHz / (83+1) = 1MHz (1µs/tick)
 * ARR = 999 : タイムアウト = (999+1) × 1µs = 1ms
 */
#define TIM4_PSC   83
#define TIM4_ARR   999

/*
 * init_interrupt: 割込み初期化関数
 * TIM4 および EXTI15_10 の NVIC を設定し，グローバル割込みを許可する
 *
 * NVIC 設定:
 *   TIM4      : INTNO_TIM4 = 30, ISER[0] bit 30
 *   EXTI15_10 : INTNO_EXTI15_10 = 40, ISER[1] bit 8 (40-32)
 */
void init_interrupt(void)
{
    /* TIM4 割込み有効化 (ISER[0] bit 30) */
    REG(TADR_NVIC_BASE + TOFF_NVIC_ISER) = (1 << INTNO_TIM4);
    /* TIM4 割込み優先度（最高優先度 = 0x00） */
    *(volatile unsigned char *)(TADR_NVIC_BASE + TOFF_NVIC_IP + INTNO_TIM4) = 0x00;

    /* EXTI15_10 割込み有効化 (ISER[1] bit 8) */
    REG(TADR_NVIC_BASE + TOFF_NVIC_ISER + 4) = (1 << (INTNO_EXTI15_10 - 32));
    /* EXTI15_10 割込み優先度 */
    *(volatile unsigned char *)(TADR_NVIC_BASE + TOFF_NVIC_IP + INTNO_EXTI15_10) = 0x00;

    /* グローバル割込み許可 */
    asm volatile("cpsie i");
}

/*
 * init_led: LED初期化関数
 * GPIOA のクロックを有効化し，LED ピン（PA5,PA6,PA7,PA8）を出力モードに設定する
 */
void init_led(void)
{
    unsigned long tmpreg;

    /* GPIOA クロック有効化 */
    REG(TADR_RCC_BASE + TOFF_RCC_AHB1ENR) |= RCC_AHB1ENR_GPIOAEN;

    /* LED ピンを出力モード（MODER = 01）に設定 */
    tmpreg = REG(TADR_GPIOA_BASE + TOFF_GPIO_MODER);
    tmpreg &= ~((0x3UL << (LED1_PIN*2)) | (0x3UL << (LED2_PIN*2)) |
                (0x3UL << (LED3_PIN*2)) | (0x3UL << (LED4_PIN*2)));
    tmpreg |=  ((GPIO_Mode_OUT << (LED1_PIN*2)) | (GPIO_Mode_OUT << (LED2_PIN*2)) |
                (GPIO_Mode_OUT << (LED3_PIN*2)) | (GPIO_Mode_OUT << (LED4_PIN*2)));
    REG(TADR_GPIOA_BASE + TOFF_GPIO_MODER) = tmpreg;

    /* プッシュプル出力タイプに設定 */
    tmpreg = REG(TADR_GPIOA_BASE + TOFF_GPIO_OTYPER);
    tmpreg &= ~((1UL << LED1_PIN) | (1UL << LED2_PIN) |
                (1UL << LED3_PIN) | (1UL << LED4_PIN));
    REG(TADR_GPIOA_BASE + TOFF_GPIO_OTYPER) = tmpreg;

    /* 出力速度 50MHz に設定 */
    tmpreg = REG(TADR_GPIOA_BASE + TOFF_GPIO_OSPEEDR);
    tmpreg &= ~((0x3UL << (LED1_PIN*2)) | (0x3UL << (LED2_PIN*2)) |
                (0x3UL << (LED3_PIN*2)) | (0x3UL << (LED4_PIN*2)));
    tmpreg |=  ((GPIO_Speed_50MHz << (LED1_PIN*2)) | (GPIO_Speed_50MHz << (LED2_PIN*2)) |
                (GPIO_Speed_50MHz << (LED3_PIN*2)) | (GPIO_Speed_50MHz << (LED4_PIN*2)));
    REG(TADR_GPIOA_BASE + TOFF_GPIO_OSPEEDR) = tmpreg;

    /* プルアップ/プルダウンなし（外部プルアップのため） */
    tmpreg = REG(TADR_GPIOA_BASE + TOFF_GPIO_PUPDR);
    tmpreg &= ~((0x3UL << (LED1_PIN*2)) | (0x3UL << (LED2_PIN*2)) |
                (0x3UL << (LED3_PIN*2)) | (0x3UL << (LED4_PIN*2)));
    REG(TADR_GPIOA_BASE + TOFF_GPIO_PUPDR) = tmpreg;

    /* 全 LED を消灯に初期化（アクティブLow: GPIO HIGH = LED OFF） */
    REG(TADR_GPIOA_BASE + TOFF_GPIO_ODR) |= ((1UL << LED1_PIN) | (1UL << LED2_PIN) |
                                              (1UL << LED3_PIN) | (1UL << LED4_PIN));
}

/*
 * set_led: LED出力関数
 * led ビットマスク: bit0=LED1, bit1=LED2, bit2=LED3, bit3=LED4 (1=ON, 0=OFF)
 * LEDはアクティブLow（外部プルアップ）: ON=GPIO LOW, OFF=GPIO HIGH
 */
void set_led(unsigned char led)
{
    unsigned long odr = REG(TADR_GPIOA_BASE + TOFF_GPIO_ODR);

    if (led & 0x01) odr &= ~(1UL << LED1_PIN); else odr |= (1UL << LED1_PIN);
    if (led & 0x02) odr &= ~(1UL << LED2_PIN); else odr |= (1UL << LED2_PIN);
    if (led & 0x04) odr &= ~(1UL << LED3_PIN); else odr |= (1UL << LED3_PIN);
    if (led & 0x08) odr &= ~(1UL << LED4_PIN); else odr |= (1UL << LED4_PIN);

    REG(TADR_GPIOA_BASE + TOFF_GPIO_ODR) = odr;
}

/*
 * set_led1_state: LED1 個別ON/OFF
 * state = ON : BSRRH に bit8 を書くことで GPIO LOW（LED点灯）
 * state = OFF: BSRRL に bit8 を書くことで GPIO HIGH（LED消灯）
 */
void set_led1_state(unsigned char state)
{
    if (state == ON)
        REG16(TADR_GPIOA_BASE + TOFF_GPIO_BSRRH) = (1 << LED1_PIN);
    else
        REG16(TADR_GPIOA_BASE + TOFF_GPIO_BSRRL) = (1 << LED1_PIN);
}

/*
 * set_led2_state: LED2 個別ON/OFF
 */
void set_led2_state(unsigned char state)
{
    if (state == ON)
        REG16(TADR_GPIOA_BASE + TOFF_GPIO_BSRRH) = (1 << LED2_PIN);
    else
        REG16(TADR_GPIOA_BASE + TOFF_GPIO_BSRRL) = (1 << LED2_PIN);
}

/*
 * set_led4_state: LED4 個別ON/OFF
 */
void set_led4_state(unsigned char state)
{
    if (state == ON)
        REG16(TADR_GPIOA_BASE + TOFF_GPIO_BSRRH) = (1 << LED4_PIN);
    else
        REG16(TADR_GPIOA_BASE + TOFF_GPIO_BSRRL) = (1 << LED4_PIN);
}

/*
 * init_sw: スライドスイッチ初期化関数
 * GPIOB のクロックを有効化し，SW ピン（PB3,PB4,PB5,PB8）を入力モードに設定する
 */
void init_sw(void)
{
    unsigned long tmpreg;

    /* GPIOB クロック有効化 */
    REG(TADR_RCC_BASE + TOFF_RCC_AHB1ENR) |= RCC_AHB1ENR_GPIOBEN;

    /* SW ピンを入力モード（MODER = 00）に設定 */
    tmpreg = REG(TADR_GPIOB_BASE + TOFF_GPIO_MODER);
    tmpreg &= ~((0x3UL << (SW1_PIN*2)) | (0x3UL << (SW2_PIN*2)) |
                (0x3UL << (SW3_PIN*2)) | (0x3UL << (SW4_PIN*2)));
    REG(TADR_GPIOB_BASE + TOFF_GPIO_MODER) = tmpreg;

    /* プルアップ/プルダウンなし（外部プルアップのため） */
    tmpreg = REG(TADR_GPIOB_BASE + TOFF_GPIO_PUPDR);
    tmpreg &= ~((0x3UL << (SW1_PIN*2)) | (0x3UL << (SW2_PIN*2)) |
                (0x3UL << (SW3_PIN*2)) | (0x3UL << (SW4_PIN*2)));
    REG(TADR_GPIOB_BASE + TOFF_GPIO_PUPDR) = tmpreg;
}

/*
 * get_sw: スライドスイッチレジスタ取得関数
 * 戻り値: bit0=SW1, bit1=SW2, bit2=SW3, bit3=SW4 (1=ON, 0=OFF)
 * アクティブLow（外部プルアップ）: SW ON時 GPIO LOW → IDR=0 → 戻り値 bit=1
 */
unsigned char get_sw(void)
{
    unsigned long idr = REG(TADR_GPIOB_BASE + TOFF_GPIO_IDR);
    unsigned char sw = 0;

    if (!(idr & (1UL << SW1_PIN))) sw |= 0x01;
    if (!(idr & (1UL << SW2_PIN))) sw |= 0x02;
    if (!(idr & (1UL << SW3_PIN))) sw |= 0x04;
    if (!(idr & (1UL << SW4_PIN))) sw |= 0x08;

    return sw;
}

/*
 * get_sw1_state: SW1 状態取得関数
 * 戻り値: ON(1)=スイッチON（閉），OFF(0)=スイッチOFF（開）
 */
unsigned char get_sw1_state(void)
{
    unsigned long idr = REG(TADR_GPIOB_BASE + TOFF_GPIO_IDR);
    return (idr & (1UL << SW1_PIN)) ? OFF : ON;
}

/*
 * init_push: プッシュスイッチ初期化関数
 * GPIOA のクロックを有効化し，PUSH ピン（PA9,PA10）を入力モードに設定する
 * EXTI10(PUSH1) および EXTI9(PUSH2) の割込みを設定する（立ち下がりエッジ検出）
 *
 * EXTICR2（TOFF_SYSCFG_EXTICR2 = 0x0010）は EXTI8-11 を管理:
 *   EXTI9  : bits[7:4]
 *   EXTI10 : bits[11:8]
 *   GPIOA  : 0x0
 */
void init_push(void)
{
    unsigned long tmpreg;

    /* GPIOA クロック有効化 */
    REG(TADR_RCC_BASE + TOFF_RCC_AHB1ENR) |= RCC_AHB1ENR_GPIOAEN;

    /* PUSH ピンを入力モードに設定 */
    tmpreg = REG(TADR_GPIOA_BASE + TOFF_GPIO_MODER);
    tmpreg &= ~((0x3UL << (PUSH1_PIN*2)) | (0x3UL << (PUSH2_PIN*2)));
    REG(TADR_GPIOA_BASE + TOFF_GPIO_MODER) = tmpreg;

    /* プルアップ/プルダウンなし（外部プルアップ＋チャタリング除去コンデンサのため） */
    tmpreg = REG(TADR_GPIOA_BASE + TOFF_GPIO_PUPDR);
    tmpreg &= ~((0x3UL << (PUSH1_PIN*2)) | (0x3UL << (PUSH2_PIN*2)));
    REG(TADR_GPIOA_BASE + TOFF_GPIO_PUPDR) = tmpreg;

    /* SYSCFG クロック有効化（EXTI 設定のため） */
    REG(TADR_RCC_BASE + TOFF_RCC_APB2ENR) |= RCC_APB2ENR_SYSCFGEN;

    /* EXTI9(PA9), EXTI10(PA10) を GPIOA に割り当て */
    /* EXTICR2 の EXTI9[7:4], EXTI10[11:8] をクリア（GPIOA = 0x0） */
    tmpreg = REG(TADR_SYSCFG_BASE + TOFF_SYSCFG_EXTICR2);
    tmpreg &= ~((0xFUL << 4) | (0xFUL << 8));
    REG(TADR_SYSCFG_BASE + TOFF_SYSCFG_EXTICR2) = tmpreg;

    /* 立ち下がりエッジトリガ有効化（ボタン押下 = 立ち下がり） */
    REG(TADR_EXTI_BASE + TOFF_EXTI_FTSR) |= ((1UL << PUSH1_PIN) | (1UL << PUSH2_PIN));

    /* 立ち上がりエッジトリガ無効化 */
    REG(TADR_EXTI_BASE + TOFF_EXTI_RTSR) &= ~((1UL << PUSH1_PIN) | (1UL << PUSH2_PIN));

    /* EXTI9, EXTI10 割込みマスク解除 */
    REG(TADR_EXTI_BASE + TOFF_EXTI_IMR) |= ((1UL << PUSH1_PIN) | (1UL << PUSH2_PIN));
}

/*
 * get_push: プッシュスイッチレジスタ取得関数
 * 戻り値: bit0=PUSH1, bit1=PUSH2 (1=ON(押されている), 0=OFF(押されていない))
 */
unsigned char get_push(void)
{
    unsigned long idr = REG(TADR_GPIOA_BASE + TOFF_GPIO_IDR);
    unsigned char push = 0;

    if (!(idr & (1UL << PUSH1_PIN))) push |= 0x01;
    if (!(idr & (1UL << PUSH2_PIN))) push |= 0x02;

    return push;
}

/*
 * init_timer4: Timer4 初期化関数
 * TIM4 を 1ms 周期で割込みが発生するよう設定してスタートする
 *
 * TIM4 クロック = 84MHz (2 × PCLK1, APB1 prescaler = DIV2)
 * PSC = 83  : カウンタクロック = 84MHz / (83+1) = 1MHz
 * ARR = 999 : タイムアウト = (999+1) × 1µs = 1ms
 */
void init_timer4(void)
{
    /* TIM4 クロック有効化 */
    REG(TADR_RCC_BASE + TOFF_RCC_APB1ENR) |= RCC_APB1ENR_TIM4EN;

    /* TIM4 制御レジスタをリセット */
    REG(TADR_TIM4_BASE + TOFF_TIM_CR1) = 0;

    /* プリスケーラ設定 */
    REG(TADR_TIM4_BASE + TOFF_TIM_PSC) = TIM4_PSC;

    /* オートリロード値設定 */
    REG(TADR_TIM4_BASE + TOFF_TIM_ARR) = TIM4_ARR;

    /* 更新割込み有効化（DIER の UIE ビット bit0） */
    REG(TADR_TIM4_BASE + TOFF_TIM_DIER) = 0x0001;

    /* 更新イベント発生（EGR の UG ビット bit0）: PSC/ARR を即時ロード */
    REG(TADR_TIM4_BASE + TOFF_TIM_EGR) = 0x0001;

    /* 更新割込みフラグをクリア */
    REG(TADR_TIM4_BASE + TOFF_TIM_SR) = 0x0000;

    /* カウンタ起動（CR1 の CEN ビット bit0） */
    REG(TADR_TIM4_BASE + TOFF_TIM_CR1) = 0x0001;
}

/*
 * clear_timer4_int: Timer4 割込みクリア関数
 * TIM4 ステータスレジスタの UIF ビット（bit0）をクリアする
 */
void clear_timer4_int(void)
{
    REG(TADR_TIM4_BASE + TOFF_TIM_SR) &= ~(1UL);
}
