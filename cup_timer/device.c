#include "device.h"

#define LED1_PIN 8U
#define LED2_PIN 7U
#define LED4_PIN 5U

#define SW1_PIN 8U
#define PUSH1_PIN 10U

#define GPIO_MODE_INPUT  0U
#define GPIO_MODE_OUTPUT 1U
#define GPIO_PULL_NONE   0U

#define TIM_CR1_CEN   0x0001U
#define TIM_DIER_UIE  0x0001U
#define TIM_SR_UIF    0x0001U
#define TIM_EGR_UG    0x0001U

#define TIM4_IRQ_BIT (1U << INTNO_TIM4)

#define TIM4_INPUT_CLOCK_HZ (PCLK1 * 2U)
#define TIM4_PRESCALER      ((TIM4_INPUT_CLOCK_HZ / 1000000U) - 1U)
#define TIM4_AUTO_RELOAD    (1000U - 1U)

static void set_gpio_mode(unsigned int port_base, unsigned int pin, unsigned int mode);
static void set_gpio_pull(unsigned int port_base, unsigned int pin, unsigned int pull);
static void set_led_state(unsigned int pin, unsigned char state);
static unsigned char read_gpio(unsigned int port_base, unsigned int pin);
static void modify_register(unsigned int addr, unsigned int mask, unsigned int value);

void init_irq(void)
{
    sil_wrw_mem((VP)(TADR_NVIC_BASE + TOFF_NVIC_ICPR), TIM4_IRQ_BIT);
    sil_wrw_mem((VP)(TADR_NVIC_BASE + TOFF_NVIC_ISER), TIM4_IRQ_BIT);
    __enable_irq();
}

void init_led(void)
{
    modify_register(TADR_RCC_BASE + TOFF_RCC_AHB1ENR, 0U,
                    RCC_AHB1ENR_GPIOAEN);

    set_gpio_mode(TADR_GPIOA_BASE, LED1_PIN, GPIO_MODE_OUTPUT);
    set_gpio_mode(TADR_GPIOA_BASE, LED2_PIN, GPIO_MODE_OUTPUT);
    set_gpio_mode(TADR_GPIOA_BASE, LED4_PIN, GPIO_MODE_OUTPUT);

    set_gpio_pull(TADR_GPIOA_BASE, LED1_PIN, GPIO_PULL_NONE);
    set_gpio_pull(TADR_GPIOA_BASE, LED2_PIN, GPIO_PULL_NONE);
    set_gpio_pull(TADR_GPIOA_BASE, LED4_PIN, GPIO_PULL_NONE);

    set_led1_state(OFF);
    set_led2_state(OFF);
    set_led4_state(OFF);
}

void set_led1_state(unsigned char state)
{
    set_led_state(LED1_PIN, state);
}

void set_led2_state(unsigned char state)
{
    set_led_state(LED2_PIN, state);
}

void set_led4_state(unsigned char state)
{
    set_led_state(LED4_PIN, state);
}

void init_slide_switch(void)
{
    modify_register(TADR_RCC_BASE + TOFF_RCC_AHB1ENR, 0U,
                    RCC_AHB1ENR_GPIOBEN);

    set_gpio_mode(TADR_GPIOB_BASE, SW1_PIN, GPIO_MODE_INPUT);
    set_gpio_pull(TADR_GPIOB_BASE, SW1_PIN, GPIO_PULL_NONE);
}

unsigned char get_sw1_state(void)
{
    /*
     * SW1 is externally pulled up, so the logical ON state appears as LOW.
     */
    return (read_gpio(TADR_GPIOB_BASE, SW1_PIN) == 0U) ? ON : OFF;
}

void init_push_switch(void)
{
    modify_register(TADR_RCC_BASE + TOFF_RCC_AHB1ENR, 0U,
                    RCC_AHB1ENR_GPIOAEN);

    set_gpio_mode(TADR_GPIOA_BASE, PUSH1_PIN, GPIO_MODE_INPUT);
    set_gpio_pull(TADR_GPIOA_BASE, PUSH1_PIN, GPIO_PULL_NONE);
}

unsigned char get_push1_state(void)
{
    /*
     * PUSH1 is connected through an inverter, so the logical ON state appears as HIGH.
     */
    return (read_gpio(TADR_GPIOA_BASE, PUSH1_PIN) != 0U) ? ON : OFF;
}

void init_timer4(void)
{
    modify_register(TADR_RCC_BASE + TOFF_RCC_APB1ENR, 0U,
                    RCC_APB1ENR_TIM4EN);

    sil_wrw_mem((VP)(TADR_TIM4_BASE + TOFF_TIM_CR1), 0U);
    sil_wrw_mem((VP)(TADR_TIM4_BASE + TOFF_TIM_PSC), TIM4_PRESCALER);
    sil_wrw_mem((VP)(TADR_TIM4_BASE + TOFF_TIM_ARR), TIM4_AUTO_RELOAD);
    sil_wrw_mem((VP)(TADR_TIM4_BASE + TOFF_TIM_CNT), 0U);
    sil_wrw_mem((VP)(TADR_TIM4_BASE + TOFF_TIM_EGR), TIM_EGR_UG);
    sil_wrw_mem((VP)(TADR_TIM4_BASE + TOFF_TIM_SR), 0U);
    sil_wrw_mem((VP)(TADR_TIM4_BASE + TOFF_TIM_DIER), TIM_DIER_UIE);
    sil_wrw_mem((VP)(TADR_TIM4_BASE + TOFF_TIM_CR1), TIM_CR1_CEN);
}

void clear_timer4_int_flag(void)
{
    modify_register(TADR_TIM4_BASE + TOFF_TIM_SR, TIM_SR_UIF, 0U);
}

static void set_gpio_mode(unsigned int port_base, unsigned int pin, unsigned int mode)
{
    unsigned int shift = pin * 2U;

    modify_register(port_base + TOFF_GPIO_MODER, (0x3U << shift), (mode << shift));
}

static void set_gpio_pull(unsigned int port_base, unsigned int pin, unsigned int pull)
{
    unsigned int shift = pin * 2U;

    modify_register(port_base + TOFF_GPIO_PUPDR, (0x3U << shift), (pull << shift));
}

static void set_led_state(unsigned int pin, unsigned char state)
{
    unsigned int odr;

    odr = sil_rew_mem((VP)(TADR_GPIOA_BASE + TOFF_GPIO_ODR));
    if (state == ON) {
        odr &= ~(1U << pin);
    }
    else {
        odr |= (1U << pin);
    }
    sil_wrw_mem((VP)(TADR_GPIOA_BASE + TOFF_GPIO_ODR), odr);
}

static unsigned char read_gpio(unsigned int port_base, unsigned int pin)
{
    return (unsigned char)((sil_rew_mem((VP)(port_base + TOFF_GPIO_IDR)) >> pin) & 0x1U);
}

static void modify_register(unsigned int addr, unsigned int mask, unsigned int value)
{
    unsigned int current;

    current = sil_rew_mem((VP)addr);
    current = (current & ~mask) | value;
    sil_wrw_mem((VP)addr, current);
}
