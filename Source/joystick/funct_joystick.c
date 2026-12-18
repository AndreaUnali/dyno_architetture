/*********************************************************************************************************
**--------------File Info---------------------------------------------------------------------------------
** File name:           funct_joystick.h
** Last modified Date:  2018-12-30
** Last Version:        V1.00
** Descriptions:        High level joystick management functions
** Correlated files:    lib_joystick.c, funct_joystick.c
**--------------------------------------------------------------------------------------------------------       
*********************************************************************************************************/

#include "lpc17xx.h"
#include "joystick.h"
#include "../led/led.h"


/*----------------------------------------------------------------------------
  Function that turns on requested led
 *----------------------------------------------------------------------------*/
void joystick_On(unsigned int num) {
	LED_Out(num);
}


enum direction read_joystick(){
	if(!(LPC_GPIO1->FIOPIN & (1u << 29))){
		LED_Out(1);
		return UP;
	}
	if(!(LPC_GPIO1->FIOPIN & (1u << 28))){
		LED_Out(3);
		return RIGHT;
	}
	if(!(LPC_GPIO1->FIOPIN &  (1u << 27))){
		return LEFT;
	}
	if(!(LPC_GPIO1->FIOPIN & (1u << 26))){
		return DOWN;
	}
	if(!(LPC_GPIO1->FIOPIN & (1u << 25))){
		return CENTER;		
	}
	return NONE;
}
