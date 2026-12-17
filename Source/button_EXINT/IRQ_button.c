#include "button.h"
#include "lpc17xx.h"
#include "timer/timer.h"
#include "../led/led.h"



extern volatile uint8_t flag_pause;
extern volatile uint8_t flag_start;
extern volatile uint8_t flag_jump;


typedef enum {
	UP, 
	WAIT_press,
	DOWN
}current_state;

struct button{
	curent_state state;
	int8_t tick_inrow;
	volatile int8_t *flag;
	int8_t pin; 
}


volatile struct button buttons[3] ={
	{UP, 0, &flag_start, 10},
	{UP, 0, &flag_pause, 11},
	{UP, 0, &flag_jump, 12}
};


void handle_button(int8_t idx){
	NVIC_DisableIRQ(EINT0_IRQn + idx);
	LPC_PINCON->PINSEL4 &= ~(3u << 20 + (2 * idx));

	buttons[idx].state = WAIT_press;
	buttons[idx].tick_inrow = 0;
	*buttons[idx].flag = 1;

	LPC_SC->EXTINT = (1u << idx);
}

 EINT0_IRQHandler(void){
	handle_button(0);
}

static void rearm_button(uint8_t idx) {
	    buttons[idx].state = UP;
		    buttons[idx].tick_inrow = 0;

			    // Ripristina la funzione EINT del pin
			    LPC_PINCON->PINSEL4 |= (1u << (20 + 2 * idx));

				    // Cancella eventuali interrupt pendenti
				    LPC_SC->EXTINT = (1u << idx);
					    NVIC_ClearPendingIRQ((IRQn_Type)(EINT0_IRQn + idx));

						    // Riabilita l'interrupt
						    NVIC_EnableIRQ((IRQn_Type)(EINT0_IRQn + idx));
}

#define DEB_ticks 4
void update_button(void){
	uint8_t pressed = !(LPC_GPIO2->FIOPIN & (1u << buttons.pin));
	for(int i = 0; i < 3; i++){
		if(buttons[i].state == UP){
			continue;
		}

		switch (buttons[i].state){

			case WAIT_press:
				if(pressed){
					buttons[i].tick_inrow++;
					if(buttons[i].tick_inrow >= DEB_ticks){
						*buttons[i].flag = 1;
						buttons[i].tick_inrow = 0;
						buttons[i].state = DOWN;
					}
				}else{
						rearm_button(i);
				}
				break;
	
			case DOWN:
				if(!pressed){
					buttons[i].tick_inrow++;
					if(buttons[i].tick_inrow >= DEB_ticks){
						rearm_button(i);		
					}
				}else{
					buttons[i].tick_inrow = 0;
					}
				break;
	
			case UP: break;
		}
	}
}

void SysTick_Handler(void) {
	    update_buttons();
}

void EINT1_IRQHandler(void){ 
	handle_button(1);
}

void EINT2_IRQHandler (void){
	handle_button(2);	
}



					

