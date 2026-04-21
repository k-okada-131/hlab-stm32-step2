#ifndef DEVICE_H
#define DEVICE_H

#include "sil.h"

#define ON  1U
#define OFF 0U

void init_irq(void);

void init_led(void);
void set_led1_state(unsigned char state);
void set_led2_state(unsigned char state);
void set_led4_state(unsigned char state);

void init_slide_switch(void);
unsigned char get_sw1_state(void);

void init_push_switch(void);
unsigned char get_push1_state(void);

void init_timer4(void);
void clear_timer4_int_flag(void);

#endif /* DEVICE_H */
