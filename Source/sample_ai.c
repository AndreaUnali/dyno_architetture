/****************************************Copyright (c)****************************************************
**                                      
**                                 http://www.powermcu.com
**
**--------------File Info---------------------------------------------------------------------------------
** File name:               main.c
** Descriptions:            The GLCD application function
**
**--------------------------------------------------------------------------------------------------------
** Created by:              AVRman
** Created date:            2010-11-7
** Version:                 v1.0
** Descriptions:            The original version
**
**--------------------------------------------------------------------------------------------------------
** Modified by:             Paolo Bernardi
** Modified date:           03/01/2020
** Version:                 v2.0
** Descriptions:            basic program for LCD and Touch Panel teaching
**
*********************************************************************************************************/

/* Includes ------------------------------------------------------------------*/
#include "LPC17xx.h"
#include "GLCD/GLCD.h" 
#include "TouchPanel/TouchPanel.h"
#include "timer/timer.h"
#include "led/led.h"
#include "button_EXINT/button.h"
#include <stdint.h>
#include <stdlib.h> // AI: rand() for the game-over message


#ifdef SIMULATOR
extern uint8_t ScaleFlag; // <- ScaleFlag needs to visible in order for the emulator to find the symbol (can be placed also inside system_LPC17xx.h but since it is RO, it needs more work)
#endif

volatile int down = 0;

volatile uint32_t time  = 10;
volatile uint32_t tot_added_time = 0;

volatile uint32_t best_score[10] = {0, 0, 0, 0, 0, 0, 0, 0,0, 0 }



// avaiable pixels (nxn) for each element 
#define DYNO_dim 5
#define CACTUS_dim 5
#define LEAF_dim 3
#define WHITE White // AI: use the LCD library color
#define SPRITE_MAX_DIM 5 // AI: fixed matrix capacity
#define SPRITE_SCALE 4   // AI: one matrix cell = 4 x 4 LCD pixels
#define GROUND_y 280




// common struct for all elements, (even dyno), to semplify the job all elements will stay in a NxN matrix 
//		ofc N must be odd, to identify the center
struct element{
	int16_t x, y; 
	uint8_t height, width;
	const uint16_t *mx;
};


#define MAX_obstacles 5 //max current obstacles
#define MIN_gab 60		// min space between 2 obstacles
#define MAX_gab 180		// max space between 2 obstacles
struct element obstacles[MAX_obstacles];
uint8_t head = 0;
uint8_t tail = 0;
uint8_t count = 0;




/*WAR: non so se tenere le posizione come argomenti per il draw_prob o prenderle direttamente dalla struttura*/

// DONE BY AI: shared drawing helpers
// Draw a square of LCD pixels, clipped to the 240 x 320 display.
static void draw_cell(int x, int y, int size, uint16_t color) {
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + size - 1;
    int y1 = y + size - 1;
    int row;

    if (x1 > 239) x1 = 239;
    if (y1 > 319) y1 = 319;
    if (x0 > x1 || y0 > y1) return;

    for (row = y0; row <= y1; row++)
        LCD_Drawline(x0, row, x1, row, color);
}

// A '1' is a colored cell; a '0' is transparent (WHITE in mx).
// x and y are the center of the sprite in LCD coordinates.
static void draw_sprite(struct element *obj, int16_t x, int16_t y,
                        uint8_t dim, const char *const mask[], uint16_t color) {
    int i, j;
    int left = x - (dim * SPRITE_SCALE) / 2;
    int top  = y - (dim * SPRITE_SCALE) / 2;

    if (obj == NULL) return;
    obj->x = x;
    obj->y = y;
    obj->dim = dim;

    for (i = 0; i < SPRITE_MAX_DIM; i++)
        for (j = 0; j < SPRITE_MAX_DIM; j++)
            obj->mx[i][j] = WHITE;

    for (i = 0; i < dim; i++) {
        for (j = 0; j < dim; j++) {
            if (mask[i][j] == '1') {
                obj->mx[i][j] = color;
                draw_cell(left + j * SPRITE_SCALE,
                          top + i * SPRITE_SCALE, SPRITE_SCALE, color);
            }
        }
    }
}

// DONE BY AI
void draw_cactus(struct element *obj, int16_t x, int16_t y) {
    static const char *const mask[CACTUS_dim] = {
        "00100",
        "10101",
        "10101",
        "11111",
        "00100"
    };
    draw_sprite(obj, x, y, CACTUS_dim, mask, 0x0400);
}

// DONE BY AI
void draw_dyno(struct element *obj, int16_t x, int16_t y) {
    static const char *const mask[DYNO_dim] = {
        "00111",
        "00110",
        "10110",
        "11110",
        "01010"
    };
    draw_sprite(obj, x, y, DYNO_dim, mask, Black);
}

// DONE BY AI
void draw_leaf(struct element *obj, int16_t x, int16_t y) {
    static const char *const mask[LEAF_dim] = {
        "011",
        "111",
        "100"
    };
    draw_sprite(obj, x, y, LEAF_dim, mask, 0x8400);
}

// calculate the next position of cactus or leaf, i need clock and sicplay refresh rate to clalcuate that properly 
 void refresh_pos(struct element** obj){
 

 }

/*
 + + + + +    
 + + + + +   
 + + + + +   
 + + + + +  
 + + + + +   
 */

// calculate the distance beetween dyno and another element
int find_distance(struct element *dyno, struct element *obstacle){
	unsigned int x = dyno->x - obstacle->x;
	unsigned int y = dyno->y - obstacle->y;
	return sqrt((x*x) + (y*y));
}


// check if the no-white pixel of dyno touch some no-white pixel of other elements in the screen in a single instant
bool check_impact(struct element obstacles[], struct element *dyno){
	// check if is possible find a contact
	if(find_distance > (DYNO_dim - 1)/2 + (obstacles[n]->dim - 1)/2) return;
	

// this is the dumbest way, for sure i can optimize that
	for(int i = 0; i < DYNO_dim; i++){
		for (int j = 0; j < DYNO_dim; j++){
			if(dyno->mx[i][j] != WHITE){
				//check the crush
			}
		}
	}

	
}


#define JUMP_high 10
#define JUMP_step 1

enum jump_state{
	ON_GROUNDING, 
	ASCENDING, 
	DESCENDING,
}

enum jump_state jump_state  = ON_GROUND;

int16_t target_y;

// fuction calls by button
void jump(struct element *dyno){
	if(jump_count >= 2){
		return;
	}

	jump_count++;
	jump_state = ASCENDING;

	target_y = GROUND_y -dyno->heigh - JUMP_high;//calculate how much high dyno go
	 
	if(jump_count == 2){
		target_y -= JUMP_heigh * (2/3); 
	}
}


// fuction calls by timer
void update_jump(struct element *dyno){

	switch (jump_state){

		case ASCENDING:
			dyno->y -= JUMP_STEP;

			if(dyno->y <= target_y){ // check if dyno reached the max height
				dyno->y = target_y;
				jump_state = DESCENDING;
			}
			break;

		case DESCENDING:
			dyno->y++;

			if(dyno->y >= GROUND_y - dyno->heigh){
				dyno->y = GROUND_y -dyno->heigh;
				jump_state = ON_GROUND;
				jump_count = 0;
			}
			break;

		case ON_GROUND:
			break;
	}
}

// da cambiare per certo, deve scrivere la linea nera orizzontale, e chiamare le funzioni per disegnare dyno, calcorare se stampare o no nuovi elementi e in caso richiamare la funzione con la corretta struttura
void refresh_interface(struct element* obstacles[], int8_t *score, int8_t *multiplier, int8_t *time) {

	for (/*all obstacles*/){
		if(obstacles[cur]->x == dyno->x)
			score += *multiplier; // don't need to multiply, if is 1 add 1, if its 2 add2 etc...

	}
	

}


//draw white back, the horizontal line ancd stop
void draw_background(void) {
	LCD_Clear(White); // white background

	LCD_DrawLine(0, 280, 239, 280, Black) // the horizontal line 
}


void draw_header(int time, int score){
	// time left
	GUI_Text(3, 48, (uint8_t*)"TIME", Grey, White);
	GUI_Text(x, 48,  (uint8_t*)time, Grey, White); //TODO: need to know where the write time finish to set the x
	
	// current score
	GUI_Text(190, 48, (uint8_t*)score, Grey, White)
}


// draw 2 blocks oone for add time and one 
void draw footer(void){

}


//TODO: a pop-up in pause to show stats
void show_stats(){

}

// DONE BY AI: title in a custom 5 x 7 pixel font + random message.
void draw_gameover(void) {
    // G, A, M, E, space, O, V, E, R. Each number encodes one row.
    static const uint8_t title[9][7] = {
        {14,17,16,23,17,17,14},
        {14,17,17,31,17,17,17},
        {17,27,21,21,17,17,17},
        {31,16,16,30,16,16,31},
        {0,0,0,0,0,0,0},
        {14,17,17,17,17,17,14},
        {17,17,17,17,17,10,4},
        {31,16,16,30,16,16,31},
        {30,17,17,30,20,18,17}
    };
    static const char *const messages[5][2] = {
        {"Era scritto nelle stelle", ""},
        {"Ne devi mangiare", "pasta asciutta ancora"},
        {"Hai perso troppo presto!!", ""},
        {"Sbagliando si impara,", "ma tu non impari mai"},
        {"Toc Toc, chi e?", "Un perdente"}
    };
    int k, row, col;
    int choice = rand() % 5;

    LCD_Clear(White);

    for (k = 0; k < 9; k++) {
        for (row = 0; row < 7; row++) {
            for (col = 0; col < 5; col++) {
                if (title[k][row] & (1u << (4 - col)))
                    draw_cell(14 + (k * 6 + col) * 4,
                              104 + row * 4, 4, 0xF800);
            }
        }
    }

    GUI_Text(12, 150, (uint8_t *)messages[choice][0], Black, White);
    if (messages[choice][1][0] != '\0')
        GUI_Text(12, 170, (uint8_t *)messages[choice][1], Black, White);
}


void pause_thegame(){
	//TODO:stop all the timer i'll do it from the buttnIRQ lib
	do{
		//show a pop-up
	}while(!button_resume);
	return;
}



/*
TODO: as the obstacles array i can put an array called "struct element *some_aesteatic[]" to drow montain in the back,
clouds, sand and others...
 */


volatile uint8_t flag_jump	 = 0;
volatile uint8_t flag_start  = 0;
volatile uint8_t flag_pause  = 0;
volatile uint8_t flag_tick	 = 0;
volatile uint8_t flag_second = 0;
typedef enum{

	READY, 
	PLAYING,
	PAUSED,
	GAMEOVER
}gamestate;

gamestate gamestate = READY;

int main(void) {
    SystemInit();
	LED_init();
    LCD_Initialization
    init_timer(0, 1000000); // refresh
    init_timer(1, 25000000); //seconds
    disable_timer(0);
    disable_timer(1);
	LED_Out(0x02)

	while (1) {
		switch (gametate){
			case READY:
				if(flag_start){
					flag_start = 0;
					enable_timer(0);
					enable_timer(1);
					gamestate = PLAYING;
				}
				break;

			case PLAYING:
				if(flag_pause){
					flag_pause = 0;
					disable_timer(0);
					disable_timer(1);
					gamestate = PAUSED;
				}

				if(flag_jump){
					flag_jump = 0;
					jump(&dyno);
				}

				if(flag_tick){
					flag_tick = 0;

					update_jump(&dyno);
					refresh_pos();
					check_impact();
					update_score();
					refresh_interface()
				}

				if(flag_second){
					flag_second = 0,

					if(time > 0){	
						time--;
					}
					draw_header(time, score);
					if(time == 0){
						gamestate = GAMEOVER;
					}

				}
				break;

			case PAUSED;
				if(flag_playing){
					flag_playing = 0;
					enable_timer(0);
					enable_timer(1);
					gamestate = PLAYING;
				}
				break;

			case GAMEOVER:

				break;
		}
	}
}

/*********************************************************************************************************
      END FILE
*********************************************************************************************************/

