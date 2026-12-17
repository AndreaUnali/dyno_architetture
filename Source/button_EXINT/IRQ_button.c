#include "button.h"
#include "lpc17xx.h"
#include "timer/timer.h"
#include "../led/led.h"


extern volatile int down;

extern void draw_interface(void);

extern volatile int8_t flag_pause;
extern volatile int8_t flag_start;
extern volatile int8_t flag_jump;

void EINT0_IRQHandler(void){

   
}

void EINT2_IRQHandler (void){
	

}


