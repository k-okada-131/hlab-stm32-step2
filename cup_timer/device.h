/*
 * 
 * Device Driver for CUP Noodle Timer
 *
 */

/*
 *  LED connected port
 */
#define LED1_PINPOS		8
#define LED2_PINPOS		7
#define LED3_PINPOS		6
#define LED4_PINPOS		5

/*
 *  LED connected bit
 */
#define LED1	(1<<LED1_PINPOS)
#define LED2	(1<<LED2_PINPOS)
#define LED3	(1<<LED3_PINPOS)
#define LED4	(1<<LED4_PINPOS)

#define LED_MASK	(LED1 | LED2 | LED3 | LED4)

/*
 *  LED Connected Port Initialize
 */ 
extern void led_init(void);

/*
 *  LED State Set
 */
extern void set_led_state(unsigned short led, unsigned char state);

/*
 *  PUSH Switch Connected Port 
 */
#define PUSH1_PINNO		9
#define PUSH2_PINNO		10

/*
 *  PUSH Switch Connected Bit
 */
#define PUSH1			(1 << PUSH1_PINNO)
#define PUSH2			(1 << PUSH2_PINNO)
#define PUSH_MASK		(PUSH1|PUSH2)

/*
 *  Initialize PUSH Switch Connected Port Function
 */
extern void switch_push_init(void);

/*
 *  Read PUSH Switch State
 */
extern unsigned int switch_push_sense(void);

/*
 *  PUSH Switch Connected Port
 */
#define SW1_PINNO	3
#define SW2_PINNO	4
#define SW3_PINNO	5
#define SW4_PINNO	6

/*
 *  PUSH Switch Connected Bit
 */
#define SW1			(1 << SW1_PINNO)
#define SW2			(1 << SW2_PINNO)
#define SW3			(1 << SW3_PINNO)
#define SW4			(1 << SW4_PINNO)
#define SW_MASK		(SW1|SW2|SW3|SW4)

/*
 *  Initialize Slide Switch Connected Port Function
 */
extern void switch_slide_init(void);

/*
 *  Read Slide Switch State
 */
extern unsigned int switch_slide_sense(void);

/*
 *  Timer4 Initialize
 *   Start 1ms Cycle 
 */
extern void timer4_init(void);

/*
 *  Timer4 Clear Interrupt
 */ 
extern void timer4_clear_int(void);

/*
 * Initalize UART2
 */
extern void uart2_init(void);

/*
 * UART2 Polling Transmit
 */
extern void uart2_pol_putc(unsigned char c);

/*
 * UART2 Polling Recive
 */
extern unsigned char uart2_pol_getc(void);

/*
 * LED and Switch state Macro
 */
#define ON		1    
#define OFF		0    

/*
 *  Set Individual LED
 */
extern void set_led1_state(unsigned char state);
extern void set_led2_state(unsigned char state);
extern void set_led4_state(unsigned char state);

/*
 *  Get Individual Slide Switch
 */
extern unsigned char get_sw1_state(void);

/*
 *  Get Individual Push Switch
 */
extern unsigned char get_push1_state(void);
