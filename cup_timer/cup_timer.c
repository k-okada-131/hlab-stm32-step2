/*
 *  TOPPERS/JSP Educative Program
 *      Toyohashi Open Platform for Embedded Real-Time Systems/
 *      Just Standard Profile Kernel
 * 
 *  Copyright (C) 2000-2003 by Embedded and Real-Time Systems Laboratory
 *                              Toyohashi Univ. of Technology, JAPAN
 *  Copyright (C) 2003-2004 by Platform Development Center
 *                              RICOH COMPANY,LTD. JAPAN
 *  Copyright (C) 2004-2018 by Embedded and Real-Time Systems Laboratory
 *                              Nagoya Univ., JAPAN
 *  Copyright (C) 2005-2006 by Nagoya University Extension Course for
 *                             Embedded Software Specialists(NEXCESS), JAPAN
 *                2014      by Nagoya University
 *                             Graduate School of Information Science
 *                             Center for Embedded Computing Systems(NCES), JAPAN
 *                2014      by Mitsuhiro Matsuura
 *
 *  The above copyright holders grant permission gratis to use,
 *  duplicate, modify, or redistribute (hereafter called use) this
 *  software (including the one made by modifying this software),
 *  provided that the following four conditions (1) through (4) are
 *  satisfied.
 * 
 *  (1) When this software is used in the form of source code, the above
 *      copyright notice, this use conditions, and the disclaimer shown
 *      below must be retained in the source code without modification.
 * 
 *  (2) When this software is redistributed in the forms usable for the
 *      development of other software, such as in library form, the above
 *      copyright notice, this use conditions, and the disclaimer shown
 *      below must be shown without modification in the document provided
 *      with the redistributed software, such as the user manual.
 * 
 *  (3) When this software is redistributed in the forms unusable for the
 *      development of other software, such as the case when the software
 *      is embedded in a piece of equipment, either of the following two
 *      conditions must be satisfied:
 * 
 *    (a) The above copyright notice, this use conditions, and the
 *        disclaimer shown below must be shown without modification in
 *        the document provided with the redistributed software, such as
 *        the user manual.
 * 
 *    (b) How the software is to be redistributed must be reported to the
 *        TOPPERS Project according to the procedure described
 *        separately.
 * 
 *  (4) The above copyright holders and the TOPPERS Project are exempt
 *      from responsibility for any type of damage directly or indirectly
 *      caused from the use of this software and are indemnified by any
 *      users or end users of this software from any and all causes of
 *      action whatsoever.
 * 
 *  THIS SOFTWARE IS PROVIDED "AS IS." THE ABOVE COPYRIGHT HOLDERS AND
 *  THE TOPPERS PROJECT DISCLAIM ANY EXPRESS OR IMPLIED WARRANTIES,
 *  INCLUDING, BUT NOT LIMITED TO, ITS APPLICABILITY TO A PARTICULAR
 *  PURPOSE. IN NO EVENT SHALL THE ABOVE COPYRIGHT HOLDERS AND THE
 *  TOPPERS PROJECT BE LIABLE FOR ANY TYPE OF DAMAGE DIRECTLY OR
 *  INDIRECTLY CAUSED FROM THE USE OF THIS SOFTWARE.
 */

/*
 *
 * Cup Noodle Timer
 *
 */
#include "sys_defs.h"
#include "device.h"

/*
 *  Prototype Declaration
 */
void main(void);                /* Main Function    */
void switch_process(void);      /* Switch Process   */
void timer_process(void);       /* Timer Process    */
void TIM4_IRQHandler(void);     /* Timer Handler    */

/*
 *  States of Timer Process
 */
enum TIMER_MODE {
	STOP_TIMER_MODE,    /* Stop Timer Mode      */
	ACT_TIMER_MODE,     /* Active Timer Mode  */
	TIMEOUT_MODE        /* Time Out Mode   */
};

/*
 *  Event Definition
 */
#define EVT_TIMER_START 0x01
#define EVT_TIMER_STOP  0x02
#define EVT_TIMER_COUNT 0x04

/*
 * Constants
 */
#define TIMER_GRANULE    250    /* Time Unit                         */
#define TO_SEC             4    /* Call time every 1s                */
#define INIT_TIME         30    /* TimeOut Time at start             */
#define TIME_UNIT         30    /* Time Up Unit                      */
#define TIMEOUT_BLINK     15    /* Blink time at timeout             */
#define ACT_INTERVAL      10    /* Interval time of Timer active LED */
#define ACT_ON_TIME        1    /* On time of Timer active LED       */

/*
 *  Global Variable
 */
volatile unsigned int BaseTime;
unsigned char Event;
unsigned char Sw1;
unsigned char Push1;


/*
 *  Main Function
 */
void
_main(void){
	unsigned int timer250 = TIMER_GRANULE;
	unsigned char sec = 0;
	unsigned char led1 = OFF;

	/*
	 * Initiliaze Hardware
	 */
	led_init();
	switch_slide_init();
	switch_push_init();
	timer4_init();

	BaseTime = 0;

	Event = 0;

	Sw1 = get_sw1_state();	    /* Get SW1 State */
	Push1 = get_push1_state();  /* Get Push1 State */

	/* Enable Interrupt */
	asm volatile("cpsie i");

	for (;;) {
		/*
		 *  Call every Unit time(0.25s)
		 */
		if (timer250 <= BaseTime) {
			switch_process();
			timer_process();
			timer250 += TIMER_GRANULE;

			/*
			 * Display Time ： 1s elapsed 
			 */
			if (++sec == TO_SEC) {
				if(led1 == ON) {
					led1 = OFF;
				} else {
					led1 = ON;
				}
				sec = 0;
				set_led1_state(led1);
			}
		}
	}
}

/*
 *  Timer Process
 */
void
timer_process(void){
	static unsigned int max_time;
	static unsigned int current_time;
	static unsigned char timer_mode = STOP_TIMER_MODE;
	static unsigned char alarm = 0;
	static unsigned char led4 = OFF;

	if (Event != 0) {   /* Event notified switch_processより通知 */
		if (Event & EVT_TIMER_START) {  /* Timer Start */
			timer_mode = ACT_TIMER_MODE;
			current_time = 0;
			max_time = INIT_TIME*1000;
		}
		if (Event & EVT_TIMER_STOP) {   /* Timer Stop */
			timer_mode = STOP_TIMER_MODE;
			alarm = 0;
		}
		if (Event & EVT_TIMER_COUNT) {  /* Timer Count */
			if (timer_mode == ACT_TIMER_MODE) {
				max_time += TIME_UNIT*1000;
			}
		}
		Event = 0;
	}

	/*
	 * Time State Process
	 */
	switch (timer_mode) {
	  /* Active Timer Mode */
	  case ACT_TIMER_MODE:
		if (current_time >= max_time) {
			/* Time Out */
			alarm = TIMEOUT_BLINK*TO_SEC;
			timer_mode = TIMEOUT_MODE;
			current_time = 0;
		} else if ((current_time % (ACT_INTERVAL*1000)) == 0) {
			/* Active notification */
			alarm = ACT_ON_TIME*TO_SEC;
		}
		current_time += TIMER_GRANULE;  /* Time Out */
		break;

	  /* Time Out Mode */
	  case TIMEOUT_MODE:
		/* Change Stop Timer Mode after 15s */
		if (current_time >= ((TIMEOUT_BLINK * TO_SEC) * TIMER_GRANULE)) {
			timer_mode = STOP_TIMER_MODE;
		}
		current_time += TIMER_GRANULE;  /* Time up */
		break;

	  /* Stop Timer Mode */
	  case STOP_TIMER_MODE:
		break;

	  default:
		break;
	}

	if (alarm > 0) {		/* if 250ms elapsed send LED4 on request */
		if (led4 == ON) {
			led4 = OFF;
		} else {
			led4 = ON;
		}
		alarm--;
	} else {				/* if no LED4 on request and LED on then turns off LED4 */
		led4 = OFF;
	}

	set_led4_state(led4);   /* Set LED4 */
}


/*
 *  Swtic Process
 */
void
switch_process(void){
	unsigned char sw;

	sw = get_sw1_state();
	if (Sw1 != sw) {
		if (sw == ON) {
			Event |= EVT_TIMER_START;
		} else {
			Event |= EVT_TIMER_STOP;
		}
		Sw1 = sw;
	}

	sw = get_push1_state();
	if (Push1 != sw) {
		if (sw == ON) {
			Event |= EVT_TIMER_COUNT;
			set_led2_state(ON);
		} else {
			set_led2_state(OFF);
		}
		Push1 = sw;
	}
}

/*
 *  TIM4 Handler
 *   Called every 1ms
 *   base_time holds elapsed time from boot time.
 */
void
TIM4_IRQHandler(void){
	BaseTime++;
	timer4_clear_int();
}
