/*********************************************************************************************************
**--------------File Info---------------------------------------------------------------------------------
** File name:           joystick.h
** Last modified Date:  2018-12-30
** Last Version:        V1.00
** Descriptions:        Atomic joystick init functions
** Correlated files:    lib_joystick.c, funct_joystick.c
**--------------------------------------------------------------------------------------------------------       
*********************************************************************************************************/

#include "LPC17xx.h"
#include "joystick.h"

/*----------------------------------------------------------------------------
  Function that initializes joysticks and switch them off
 *----------------------------------------------------------------------------*/
// helped by ai
void joystick_init(void) {
	/* joystick all direction functionality */
	LPC_PINCON->PINSEL3 &= ~(0x33FFu << 18);	
	/* joystick center functionality */
	LPC_GPIO1->FIODIR   &= ~(0x1Fu << 25);	/
}
