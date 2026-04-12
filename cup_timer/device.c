/*
 * 
 * Device Driver for CUP Noodle Timer
 *
 */
#include "sys_defs.h"
#include "device.h"

/*
 *  Programmable I/O Port
 */
#define TADR_SYSCFG_EXTICR	0x40013808	/* EXTI CONF Register */
#define TADR_EXTI_IMR		0x40013C00	/* EXTI INT MASK Register */
#define TADR_EXTI_EMR		0x40013C04	/* EXTI EVENT MASK Register */
#define TADR_EXTI_RTSR		0x40013C08	/* EXTI RISE TRIGGER Register */
#define TADR_EXTI_FTSR		0x40013C0C	/* EXTI FALL TRIGGER Register */
#define TADR_EXTI_PR		0x40013C14	/* EXTI PEND Register */
#define TADR_RCC_AHB1ENR	0x40023830	/* RCC AHB1ENR Register */
#define TADR_RCC_APB2ENR	0x40023844	/* RCC APB2EN Register */
#define TADR_GPIOA_MODER	0x40020000	/* A Port MODE Register */
#define TADR_GPIOA_ODR		0x40020014	/* A Port Output Data Register */
#define TADR_GPIOA_PUPDR	0x4002000C	/* A Port PUPD Register */
#define TADR_GPIOA_IDR		0x40020010	/* A Port ID Register */
#define TADR_GPIOB_MODER	0x40020400	/* B Port MODE Register */
#define TADR_GPIOB_PUPDR	0x4002040C	/* B Port PUPD Register */
#define TADR_GPIOB_IDR		0x40020410	/* B Port ID Register */
#define TADR_SCB_AIRCR		0xE000ED0C	/* SCB AIRCR Register */
#define TADR_NVIC_ISER		0xE000E100	/* NVIC INT SET ENABLE Register */
#define TADR_NVIC_ICER		0xE000E180	/* NVIC INT CLR ENABLE Register */
#define TADR_NVIC_IP		0xE000E400	/* NVIC IP Register */

#define TREG_SYSCFG_EXTICR	((volatile unsigned long *)(TADR_SYSCFG_EXTICR))	/* EXTI CONF Register */
#define TREG_EXTI_IMR		((volatile unsigned long *)(TADR_EXTI_IMR))			/* EXTI INT MASK Register */
#define TREG_EXTI_EMR		((volatile unsigned long *)(TADR_EXTI_EMR))			/* EXTI EVENT MASK Register */
#define TREG_EXTI_RTSR		((volatile unsigned long *)(TADR_EXTI_RTSR))		/* EXTI RISE TRIGGER Register */
#define TREG_EXTI_FTSR		((volatile unsigned long *)(TADR_EXTI_FTSR))		/* EXTI FALL TRIGGER Register */
#define TREG_EXTI_PR		((volatile unsigned long *)(TADR_EXTI_PR))			/* EXTI PEND Register */
#define TREG_RCC_AHB1ENR	((volatile unsigned long *)(TADR_RCC_AHB1ENR))		/* RCC AHB1EN Register */
#define TREG_RCC_APB2ENR	((volatile unsigned long *)(TADR_RCC_APB2ENR))		/* RCC APB2EN Register */
#define TREG_GPIOA_MODER	((volatile unsigned long *)(TADR_GPIOA_MODER))		/* A Port MODE Register */
#define TREG_GPIOA_ODR		((volatile unsigned long *)(TADR_GPIOA_ODR))		/* A Port Output Data Register */
#define TREG_GPIOA_PUPDR	((volatile unsigned long *)(TADR_GPIOA_PUPDR))		/* A Port PUPD Register */
#define TREG_GPIOA_IDR		((volatile unsigned long *)(TADR_GPIOA_IDR))		/* A Port ID Register */
#define TREG_GPIOB_MODER	((volatile unsigned long *)(TADR_GPIOB_MODER))		/* B Port MODE Register */
#define TREG_GPIOB_PUPDR	((volatile unsigned long *)(TADR_GPIOB_PUPDR))		/* B Port OUT PUPD Register */
#define TREG_GPIOB_IDR		((volatile unsigned long *)(TADR_GPIOB_IDR))		/* B Port ID Register */
#define TREG_SCB_AIRCR		((volatile unsigned long *)(TADR_SCB_AIRCR))
#define TREG_NVIC_ISER		((volatile unsigned long *)(TADR_NVIC_ISER))		/* NVIC INT SET ENABLE Register */
#define TREG_NVIC_ICER		((volatile unsigned long *)(TADR_NVIC_ISER))		/* NVIC INT CLR ENABLE Register */
#define TREG_NVIC_IP		((volatile unsigned long *)(TADR_NVIC_IP))			/* NVIC IP Register */

#define EXTI_PortSourceGPIOA   (0x00)

/*
 *  GPIO VALUE
 */
#define GPIO_Mode_IN		0x00
#define GPIO_Mode_OUT		GPIO_MODER_MODER0
#define GPIO_Mode_AF		GPIO_MODER_MODER1
#define GPIO_Mode_AN		GPIO_MODER_MODER2

#define GPIO_OType_PP		0x00
#define GPIO_Speed_50MHz	GPIO_OSPEEDER_OSPEEDR1

#define GPIO_PuPd_NOPULL	0x00
#define GPIO_PuPd_UP		GPIO_PUPDR_PUPDR0
#define GPIO_PuPd_DOWN		GPIO_PUPDR_PUPDR1

/*
 * NVIC Priority Offset
 */
#define NVIC_PRI_OFFSET 4

/*
 * Initialize Interrupt
 */
void
init_int(unsigned char no, unsigned char pri){
	unsigned char tmppri;
	unsigned int  regno;
	unsigned int  offset;
	unsigned int  reg;

	/* Set value  */
	tmppri = pri << NVIC_PRI_OFFSET;
	/* Registor number */
	regno = no >> 2;
	/* Bit offset */
	offset = 8 * (no & 0x03);

	/* Set Priority */
	reg = TREG_NVIC_IP[regno];
	reg &= ~(0xFF << offset);
	reg |= tmppri << offset;
	TREG_NVIC_IP[regno] = reg;

	/* Enable the Selected IRQ Channels */
	TREG_NVIC_ISER[no >> 0x05] = 0x01 << (no & 0x1F);
}

/*
 *  LED Connected Port Initialize
 */ 
void
led_init(void){
	unsigned long reg;

	*TREG_RCC_AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

	/* Set As Output Mode */
	reg = *TREG_GPIOA_MODER & ~(0x03 << (LED1_PINPOS * 2));
	*TREG_GPIOA_MODER = reg | (0x01 << (LED1_PINPOS * 2));

	reg = *TREG_GPIOA_MODER & ~(0x03 << (LED2_PINPOS * 2));
	*TREG_GPIOA_MODER = reg | (0x01 << (LED2_PINPOS * 2));

	reg = *TREG_GPIOA_MODER & ~(0x03 << (LED3_PINPOS * 2));
	*TREG_GPIOA_MODER = reg | (0x01 << (LED3_PINPOS * 2));

	reg = *TREG_GPIOA_MODER & ~(0x03 << (LED4_PINPOS * 2));
	*TREG_GPIOA_MODER = reg | (0x01 << (LED4_PINPOS * 2));
}

/*
 *  LED Set Function
 */
void
led_out(unsigned short led_data){
	unsigned int reg;
	
	reg = *TREG_GPIOA_ODR;
	reg = reg & ~LED_MASK;

	led_data = led_data & LED_MASK;
	
	reg = reg | led_data;
	*TREG_GPIOA_ODR = reg;
}

/*
 * Connect EXTI Line to GPIO Pin
 */
void
connect_exti_to_gpioa(unsigned int pinpos) {
	unsigned long reg;

	/* Connect Button EXTI Line to Button GPIO Pin */
	reg = 0x04 * (pinpos & 0x03);
	TREG_SYSCFG_EXTICR[pinpos >> 0x02] &= ~(0x0F << reg);
	TREG_SYSCFG_EXTICR[pinpos >> 0x02] |= EXTI_PortSourceGPIOA << reg;
}

/*
 * Initilize EXTI
 */
void
init_exti(unsigned int pinpos) {
	/* Configure Button EXTI line */
	/* Clear EXTI line configuration */
	*TREG_EXTI_IMR &= ~(1<<pinpos);
	*TREG_EXTI_EMR &= ~(1<<pinpos);
	*TREG_EXTI_IMR |= 1<<pinpos;

	/* Clear Rising Falling edge configuration */
	*TREG_EXTI_RTSR &= ~(1<<pinpos);
	*TREG_EXTI_FTSR &= ~(1<<pinpos);
	*TREG_EXTI_RTSR |= 1<<pinpos;
}

/*
 *  Initialize PUSH Switch Connected Port Function
 */
void
switch_push_init(void){
	/* Set as input port */
	/* Enable the BUTTON Clock */
	*TREG_RCC_AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

	/* Configure Button pin as input */
	*TREG_GPIOA_MODER &= ~(0x03 << (PUSH1_PINNO * 2));
	*TREG_GPIOA_MODER &= ~(0x03 << (PUSH2_PINNO * 2));

	/* Pull-up Pull down resistor configuration*/
	*TREG_GPIOA_PUPDR &= ~(0x03 << (PUSH1_PINNO * 2));
	*TREG_GPIOA_PUPDR &= ~(0x03 << (PUSH2_PINNO * 2));
}

/*
 *  Read PUSH Switch State
 */
unsigned int
switch_push_sense(void){
	unsigned int reg;

	reg = *TREG_GPIOA_IDR;

	return reg & PUSH_MASK;
}

/*
 *  Initialize Slide Switch Connected Port Function
 */
void
switch_slide_init(void){
	/* Enable the BUTTON Clock */
	*TREG_RCC_AHB1ENR |= RCC_AHB1ENR_GPIOBEN;

	/* Configure Button pin as input */
	*TREG_GPIOB_MODER &= ~(0x03 << (SW1_PINNO * 2));
	
	*TREG_GPIOB_MODER &= ~(0x03 << (SW2_PINNO * 2));
	*TREG_GPIOB_MODER &= ~(0x03 << (SW3_PINNO * 2));
	*TREG_GPIOB_MODER &= ~(0x03 << (SW4_PINNO * 2));

	/* Pull-up Pull down resistor configuration*/
	*TREG_GPIOB_PUPDR &= ~(0x03 << (SW1_PINNO * 2));
	*TREG_GPIOB_PUPDR &= ~(0x03 << (SW2_PINNO * 2));
	*TREG_GPIOB_PUPDR &= ~(0x03 << (SW3_PINNO * 2));
	*TREG_GPIOB_PUPDR &= ~(0x03 << (SW4_PINNO * 2));
}

/*
 *  Read Slide Switch State
 */
unsigned int
switch_slide_sense(void){
	unsigned int reg;

	reg = *TREG_GPIOB_IDR;

	return reg & SW_MASK;
}

/*
 *  UART2 Register
 */
#define TADR_RCC_APB1ENR	0x40023840	/* RCC APB1EN Register */
#define TADR_GPIOA_OTYPER	0x40020004	/* A Port OUT TYPE Register */
#define TADR_GPIOA_OSPEEDR	0x40020008	/* A Port OSPEEDR Register */
#define TADR_GPIOA_AFR0		0x40020020	/* A Port AFR0 Register */
#define TADR_USART2_SR		0x40004400	/* USART2 SR Register */
#define TADR_USART2_DR		0x40004404	/* USART2 DR Register */
#define TADR_USART2_BRR		0x40004408	/* USART2 BRR Register */
#define TADR_USART2_CR1		0x4000440C	/* USART2 CR1 Register */
#define TADR_USART2_CR2		0x40004410	/* USART2 CR2 Register */
#define TADR_USART2_CR3		0x40004414	/* USART2 CR3 Register */

#define TREG_RCC_APB1ENR	((volatile unsigned long *)(TADR_RCC_APB1ENR))		/* RCC APB1EN Register */
#define TREG_GPIOA_OTYPER	((volatile unsigned long *)(TADR_GPIOA_OTYPER))		/* A Port OUT TYPE Register */
#define TREG_GPIOA_OSPEEDR	((volatile unsigned long *)(TADR_GPIOA_OSPEEDR))	/* A Port OUT SPEED Register */
#define TREG_GPIOA_AFR0		((volatile unsigned long *)(TADR_GPIOA_AFR0))		/* A Port OUT AFR0 Register */
#define TREG_USART2_SR		((volatile unsigned short *)(TADR_USART2_SR))		/* USART2 SR Register */
#define TREG_USART2_DR		((volatile unsigned short *)(TADR_USART2_DR))		/* USART2 DR Register */
#define TREG_USART2_BRR		((volatile unsigned short *)(TADR_USART2_BRR))		/* USART2 BRR Register */
#define TREG_USART2_CR1		((volatile unsigned short *)(TADR_USART2_CR1))		/* USART2 CR1 Register */
#define TREG_USART2_CR2		((volatile unsigned short *)(TADR_USART2_CR2))		/* USART2 CR2 Register */
#define TREG_USART2_CR3		((volatile unsigned short *)(TADR_USART2_CR3))		/* USART2 CR3 Register */

/*
 *  GPIO PIN POSITION
 */
#define TX2_PINPOS		 2
#define RX2_PINPOS		 3

/*
 *  AF 7 selection
 */
#define GPIO_AF_USART1		0x07	/* USART1 Alternate Function mapping */
#define GPIO_AF_USART2		0x07	/* USART2 Alternate Function mapping */
#define GPIO_AF_USART3		0x07	/* USART3 Alternate Function mapping */
#define GPIO_AF_I2S3ext		0x07	/* I2S3ext Alternate Function mapping */

/*
 *  USART Word Length
 */
#define USART_WordLength_8b	0x0000
#define USART_WordLength_9b	USART_CR1_M

/*
 *  USART Stop Bits
 */ 
#define USART_StopBits_1		0x0000
#define USART_StopBits_0_5		USART_CR2_STOP_0
#define USART_StopBits_2		USART_CR2_STOP_1
#define USART_StopBits_1_5		USART_CR2_STOP

/*
 *  USART Parity
 */
#define USART_Parity_No			0x0000
#define USART_Parity_Even		USART_CR1_PCE
#define USART_Parity_Odd		(USART_CR1_PCE | USART_CR1_PS) 

/*
 *  USART MODE
 */
#define USART_Mode_Rx		USART_CR1_RE
#define USART_Mode_Tx		USART_CR1_TE

/** @defgroup USART_Hardware_Flow_Control 
  * @{
  */ 
#define USART_HardwareFlowControl_None		0x0000
#define USART_HardwareFlowControl_RTS		USART_CR3_RTSE
#define USART_HardwareFlowControl_CTS		USART_CR3_CTSE
#define USART_HardwareFlowControl_RTS_CTS	(USART_CR3_RTSE | USART_CR3_CTSE)

#define CR1_CLEAR_MASK		(USART_CR1_M | USART_CR1_PCE | USART_CR1_PS | USART_CR1_TE | USART_CR1_RE)
#define CR3_CLEAR_MASK		(USART_CR3_RTSE | USART_CR3_CTSE)

/*
 * Initalize UART2
 */
void
uart2_init(void){
	unsigned int  tmpreg = 0x00, apbclock = 0x00;
	unsigned int  integerdivider = 0x00;
	unsigned int  fractionaldivider = 0x00;

	/* enable APB1 peripheral clock for USART2 */
	*TREG_RCC_APB1ENR |= RCC_APB1ENR_USART2EN;

	/* enable the peripheral clock for the pins used by USART2, PA2 for TX and PA3 for RX */
	*TREG_RCC_AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

	/* This sequence sets up the TX pin so they work correctly with the USART2 peripheral */
	*TREG_GPIOA_MODER &= ~(GPIO_MODER_MODER2 << (TX2_PINPOS*2));
	*TREG_GPIOA_MODER |= GPIO_Mode_AF << (TX2_PINPOS*2);

	/* Speed mode configuration */
	*TREG_GPIOA_OSPEEDR &= ~(GPIO_OSPEEDER_OSPEEDR2 << (TX2_PINPOS*2));
	*TREG_GPIOA_OSPEEDR |= GPIO_Speed_50MHz << (TX2_PINPOS*2);

	/* Output mode configuration*/
	*TREG_GPIOA_OTYPER &= ~(GPIO_OTYPER_OT << TX2_PINPOS);
	*TREG_GPIOA_OTYPER |= GPIO_OType_PP << TX2_PINPOS;

	/* Pull-up Pull down resistor configuration*/
	*TREG_GPIOA_PUPDR &= ~(GPIO_PUPDR_PUPDR2 << (TX2_PINPOS*2));
	*TREG_GPIOA_PUPDR |= GPIO_PuPd_UP << (TX2_PINPOS*2);

	/* This sequence sets up the RX pin so they work correctly with the USART2 peripheral */
	*TREG_GPIOA_MODER &= ~(GPIO_MODER_MODER2 << (RX2_PINPOS*2));
	*TREG_GPIOA_MODER |= GPIO_Mode_AF << (RX2_PINPOS*2);

	/* Speed mode configuration */
	*TREG_GPIOA_OSPEEDR &= ~(GPIO_OSPEEDER_OSPEEDR2 << (RX2_PINPOS*2));
	*TREG_GPIOA_OSPEEDR |= GPIO_Speed_50MHz << (RX2_PINPOS*2);

	/* Output mode configuration*/
	*TREG_GPIOA_OTYPER &= ~(GPIO_OTYPER_OT << RX2_PINPOS);
	*TREG_GPIOA_OTYPER |= GPIO_OType_PP << RX2_PINPOS;

	/* Pull-up Pull down resistor configuration*/
	*TREG_GPIOA_PUPDR &= ~(GPIO_PUPDR_PUPDR2 << (RX2_PINPOS*2));
	*TREG_GPIOA_PUPDR |= GPIO_PuPd_UP << (RX2_PINPOS*2);

	/* The RX and TX pins are now connected to their AF so that the USART2 can take over control of the pins */
	*TREG_GPIOA_AFR0 &= ~(0xF << ((TX2_PINPOS & 0x07) * 4));
	*TREG_GPIOA_AFR0 |= GPIO_AF_USART2 << ((TX2_PINPOS & 0x07) * 4);

	*TREG_GPIOA_AFR0 &= ~(0xF << ((RX2_PINPOS & 0x07) * 4));
	*TREG_GPIOA_AFR0 |= GPIO_AF_USART2 << ((RX2_PINPOS & 0x07) * 4);

	/* Configure the USART Stop Bits, Clock, CPOL, CPHA and LastBit :
	   Set STOP[13:12] bits according to USART_StopBits value */
	*TREG_USART2_CR2 &= ~USART_CR2_STOP;
	*TREG_USART2_CR2 |= USART_StopBits_1;

	/* Configure the USART Word Length, Parity and mode: 
	   Set the M bits according to USART_WordLength value 
	   Set PCE and PS bits according to USART_Parity value
	   Set TE and RE bits according to USART_Mode value */
	*TREG_USART2_CR1 &= ~CR1_CLEAR_MASK;
	*TREG_USART2_CR1 |= USART_WordLength_8b | USART_Parity_No | USART_Mode_Rx | USART_Mode_Tx;

	/* Configure the USART HFC : 
	   Set CTSE and RTSE bits according to USART_HardwareFlowControl value */
	*TREG_USART2_CR3 &= ~CR3_CLEAR_MASK;
	*TREG_USART2_CR3 |= USART_HardwareFlowControl_None;

	apbclock = PCLK1;

	/* Determine the integer part */
	integerdivider = (25 * apbclock) / (4 * DEFAULT_SPEED);	/* 16 Samples */
	tmpreg = (integerdivider / 100) << 4;
	fractionaldivider = integerdivider - (100 * (tmpreg >> 4));
	tmpreg |= (((fractionaldivider * 16) + 50) / 100) & 0x0F;
	/* Write to USART BRR register */
	*TREG_USART2_BRR = tmpreg;

	*TREG_USART2_CR1 |= USART_CR1_RXNEIE;

	/* Enable Interrupt */
	init_int(INTNO_USART2, 0x0E);

	/* Enable the selected USART by setting the UE bit in the CR1 register */
	*TREG_USART2_CR1 |= USART_CR1_UE;
}

/*
 * UART2 Polling Recive
 */
unsigned char
uart2_pol_getc(void){
	/* Wait until data recived */
	while((*TREG_USART2_SR & USART_SR_RXNE) == 0);

	/* Recive data */
	return (unsigned char)(*TREG_USART2_DR);
}

/*
 * UART2 Polling Transmit
 */
void
uart2_pol_putc(unsigned char c){
	/* Wait until transmit buffer enpty */
	while((*TREG_USART2_SR & USART_SR_TC) == 0);

	/* Transmit data */
	*TREG_USART2_DR = c;
}

/*
 *  Timer4 Register
 */
#define TADR_RCC_APB1ENR    0x40023840	/* RCC APB1EN Register */
#define TADR_TIM4_CR1       0x40000800	/* TIM4 CR1 Register */
#define TADR_TIM4_DIER      0x4000080C	/* TIM4 DIER Register */
#define TADR_TIM4_SR        0x40000810	/* TIM4 SR Register */
#define TADR_TIM4_EGR       0x40000814	/* TIM4 EGR Register */
#define TADR_TIM4_PSC       0x40000828	/* TIM4 PSC Register */
#define TADR_TIM4_ARR       0x4000082C	/* TIM4 ARR Register */

#define TREG_RCC_APB1ENR    ((volatile unsigned long *)(TADR_RCC_APB1ENR))		/* RCC APB1EN Register */
#define TREG_TIM4_CR1       ((volatile unsigned short *)(TADR_TIM4_CR1))		/* TIM4 CR1 Register */
#define TREG_TIM4_DIER      ((volatile unsigned short *)(TADR_TIM4_DIER))		/* TIM4 DIER Register */
#define TREG_TIM4_SR        ((volatile unsigned short *)(TADR_TIM4_SR))			/* TIM4 SR Register */
#define TREG_TIM4_EGR       ((volatile unsigned short *)(TADR_TIM4_EGR))		/* TIM4 EGR Register */
#define TREG_TIM4_PSC       ((volatile unsigned short *)(TADR_TIM4_PSC))		/* TIM4 PSC Register */
#define TREG_TIM4_ARR       ((volatile unsigned short *)(TADR_TIM4_ARR))		/* TIM4 ARR Register */

#define TIMER_COUNT         1000 /* 1ms */

/*
 *  Timer CR1 set value
 */
#define TIM_CR1_CEN         0x0001		/* Counter enable */
#define TIM_CR1_UDIS        0x0002		/* Update disable */
#define TIM_CR1_URS         0x0004		/* Update request source */
#define TIM_CR1_OPM         0x0008		/* One pulse mode */
#define TIM_CR1_DIR         0x0010		/* Direction */

#define TIM_CR1_CMS         0x0060		/* CMS[1:0] bits (Center-aligned mode selection) */
#define TIM_CR1_CMS_0       0x0020		/* Bit 0 */
#define TIM_CR1_CMS_1       0x0040		/* Bit 1 */

#define TIM_CR1_ARPE        0x0080		/* Auto-reload preload enable */

#define TIM_CR1_CKD         0x0300		/* CKD[1:0] bits (clock division) */
#define TIM_CR1_CKD_0       0x0100		/* Bit 0 */
#define TIM_CR1_CKD_1       0x0200		/* Bit 1 */

/*
 *  Timer DIER set value
 */
#define  TIM_DIER_UIE       0x0001		/* Update interrupt enable */
#define  TIM_DIER_CC1IE     0x0002		/* Capture/Compare 1 interrupt enable */
#define  TIM_DIER_CC2IE     0x0004		/* Capture/Compare 2 interrupt enable */
#define  TIM_DIER_CC3IE     0x0008		/* Capture/Compare 3 interrupt enable */
#define  TIM_DIER_CC4IE     0x0010		/* Capture/Compare 4 interrupt enable */
#define  TIM_DIER_COMIE     0x0020		/* COM interrupt enable */
#define  TIM_DIER_TIE       0x0040		/* Trigger interrupt enable */
#define  TIM_DIER_BIE       0x0080		/* Break interrupt enable */
#define  TIM_DIER_UDE       0x0100		/* Update DMA request enable */
#define  TIM_DIER_CC1DE     0x0200		/* Capture/Compare 1 DMA request enable */
#define  TIM_DIER_CC2DE     0x0400		/* Capture/Compare 2 DMA request enable */
#define  TIM_DIER_CC3DE     0x0800		/* Capture/Compare 3 DMA request enable */
#define  TIM_DIER_CC4DE     0x1000		/* Capture/Compare 4 DMA request enable */
#define  TIM_DIER_COMDE     0x2000		/* COM DMA request enable */
#define  TIM_DIER_TDE       0x4000		/* Trigger DMA request enable */

/*
 *  Timer SR set value
 */
#define  TIM_SR_UIF         0x0001		/* Update interrupt Flag */
#define  TIM_SR_CC1IF       0x0002		/* Capture/Compare 1 interrupt Flag */
#define  TIM_SR_CC2IF       0x0004		/* Capture/Compare 2 interrupt Flag */
#define  TIM_SR_CC3IF       0x0008		/* Capture/Compare 3 interrupt Flag */
#define  TIM_SR_CC4IF       0x0010		/* Capture/Compare 4 interrupt Flag */
#define  TIM_SR_COMIF       0x0020		/* COM interrupt Flag */
#define  TIM_SR_TIF         0x0040		/* Trigger interrupt Flag */
#define  TIM_SR_BIF         0x0080		/* Break interrupt Flag */
#define  TIM_SR_CC1OF       0x0200		/* Capture/Compare 1 Overcapture Flag */
#define  TIM_SR_CC2OF       0x0400		/* Capture/Compare 2 Overcapture Flag */
#define  TIM_SR_CC3OF       0x0800		/* Capture/Compare 3 Overcapture Flag */
#define  TIM_SR_CC4OF       0x1000		/* Capture/Compare 4 Overcapture Flag */

/*
 *  Prescaler load mode
 */
#define TIM_PSCReloadMode_Update    0x0000
#define TIM_PSCReloadMode_Immediate 0x0001

/*
 *  Timer4 Initialize
 */
void
timer4_init(void){
	unsigned short PrescalerValue = 0;
	unsigned short tmpcr1 = *TREG_TIM4_CR1;

	/*
	 *  Initliaze timer related clock
	 */
	/* Enable TIM4 clock */
	*TREG_RCC_APB1ENR |= RCC_APB1ENR_TIM4EN;

    /* Set counter mode */
	tmpcr1 &= ~(TIM_CR1_DIR | TIM_CR1_CMS);

	/* Set clock divider setting */
    tmpcr1 &=  ~TIM_CR1_CKD;
    tmpcr1 |= 0;
	*TREG_TIM4_CR1 = tmpcr1;

	PrescalerValue = ((SYSTEMCORECLOCK /1) / 1000000) - 1;

	/* Set reload counter */
	*TREG_TIM4_ARR = TIMER_COUNT-1;

	/* Set prescaler value */
	*TREG_TIM4_PSC = PrescalerValue;

	/*Generate an update event to reload the Prescaler 
      and the repetition counter(only for TIM1 and TIM8) value immediatly */
	*TREG_TIM4_EGR = TIM_PSCReloadMode_Immediate;

	/* Enable TIM4 Preload register on ARR */
	*TREG_TIM4_CR1 |= TIM_CR1_ARPE;
	*TREG_TIM4_SR = 0x0000;

	/* Count start */
	*TREG_TIM4_CR1 |= TIM_CR1_CEN;

	/* Init int  */
	*TREG_TIM4_DIER |= TIM_DIER_UIE;
	init_int(INTNO_TIM4, 0x0E);
}

/*
 *  Timer4 Clear Interrupt
 */ 
void
timer4_clear_int(void) {
	*TREG_TIM4_SR = 0x0000;
	(void)*TREG_TIM4_SR;
}

/*
 *  LED State Variable
 */
unsigned short LedState;

/*
 *  Set Individual LED
 */
void 
set_led_state(unsigned short led, unsigned char state){
	if (state == ON) {
		LedState = LedState | led;
	} else {
		LedState = LedState & ~led;
	}
	led_out(LedState);
}

void
set_led1_state(unsigned char state){ 
	set_led_state(LED1, state);
}

void
set_led2_state(unsigned char state){
	set_led_state(LED2, state);
}

void
set_led4_state(unsigned char state){
	set_led_state(LED4, state);
}

/*
 *  Get Individual Slide Switch
 */
unsigned char
get_sw1_state(void) {
	if((switch_slide_sense() & SW1) == SW1){
		return ON;
	}
	else {
		return OFF;
	}
}

/*
 *  Get Individual Push Switch
 */
unsigned char
get_push1_state(void){
	if((switch_push_sense() & PUSH1) == PUSH1){
		return ON;
	}
	else {
		return OFF;
	}
}
