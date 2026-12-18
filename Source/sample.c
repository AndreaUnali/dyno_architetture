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

//-----------SEZIONE 01 - INCLUDES E CONFIGURAZIONE SIMULATORE------------

/* Includes ------------------------------------------------------------------*/
#include "LPC17xx.h"
#include "GLCD/GLCD.h" 
#include "TouchPanel/TouchPanel.h"
#include "timer/timer.h"
#include "led/led.h"
#include "button_EXINT/button.h"
#include "joystick/joystick.h"
#include "adc/adc.h"

#include <stdint.h>
#include <stdlib.h> // AI: rand() for the game-over message
#include <stdio.h>  // snprintf for the status bar

#ifdef SIMULATOR
extern uint8_t ScaleFlag; // <- ScaleFlag needs to visible in order for the emulator to find the symbol (can be placed also inside system_LPC17xx.h but since it is RO, it needs more work)
#endif

//-----------SEZIONE 02 - COSTANTI, STRUTTURE E DATI DI GIOCO------------

// avaiable pixels (nxn) for each element 
#define DYNO_dim 12
#define CACTUS_dim 14
#define LEAF_dim 7
#define WHITE White // AI: use the LCD library color
#define SPRITE_SCALE 2   // AI: one matrix cell = 2 x 2 LCD pixels
#define GROUND_y 280




// x,y: top-left corner in LCD pixels; height,width: sprite cells.
struct element {
    int16_t x, y;
    uint8_t height, width;
    const uint16_t *mx;
};

struct element dyno;
uint32_t score = 0;
uint8_t multiplier = 1;

volatile int down = 0;

volatile uint32_t time = 10;
volatile uint32_t tot_added_time = 0;

volatile uint32_t best_score[10] = {0, 0, 0, 0, 0, 0, 0, 0,0, 0 };

#define MAX_obstacles 3 //max current obstacles
#define MIN_gap 200		// min space between 2 obstacles
#define MAX_gap 225		// max space between 2 obstacles

#define JUMP_high 26
#define JUMP_length 128
#define DOUBLE_length 152
#define DOUBLE_high (JUMP_high + JUMP_high * 2 / 3)
#define MIN_speed 2
#define DEFAULT_speed 5
#define MAX_speed 8

//-----------SEZIONE 03 - FLAG INTERRUPT E MACCHINA A STATI------------

volatile uint8_t flag_jump	 = 0;
volatile uint8_t flag_start  = 0;
volatile uint8_t flag_pause  = 0;
volatile uint8_t flag_tick	 = 0;
volatile uint8_t flag_second = 0;
volatile uint8_t flag_bonus  = 0;
volatile uint8_t bonus_time  = 0;
volatile uint8_t last_bonus  = 0;

volatile enum direction required_direction = NONE;
typedef enum{

	READY, 
	PLAYING,
	PAUSED,
	GAMEOVER,
	STATS
} GameState;

volatile GameState gamestate = READY;

//-----------SEZIONE 04 - MATRICI GRAFICHE DEGLI SPRITE------------

// DONE BY AI: shared RGB565 matrices in read-only memory.
static const uint16_t cactus_sprite[CACTUS_dim * CACTUS_dim] = {
    White, White, White, White, White, 0xF7BE, 0xF7BE, 0xF7BE, White, White, White, White, White, White,
    White, White, White, White, White, 0xF1A6, 0xF1A6, 0xF1A6, 0xF1A6, White, White, White, White, White,
    White, White, White, White, 0xB0C4, 0xF1A6, 0xF1A6, 0xF1A6, 0xF1A6, 0xB0C4, White, White, White, White,
    White, White, White, White, 0xF7BE, 0xF7BE, 0xF7BE, 0xF7BE, 0xF7BE, 0xF7BE, White, White, White, White,
    White, 0xF7BE, 0xF7BE, White, White, 0x04A6, 0x37CD, 0x37CD, 0x04A6, White, White, White, White, White,
    White, 0xF1A6, 0xF1A6, 0xF1A6, White, 0x04A6, 0x37CD, 0x9FCE, 0x04A6, White, White, 0xF7BE, 0xF7BE, White,
    0xF7BE, 0xF1A6, 0xF1A6, 0xB0C4, 0xF7BE, 0x04A6, 0x37CD, 0x9FCE, 0x04A6, White, 0xF1A6, 0xF1A6, 0xF1A6, White,
    0xF7BE, 0xF7BE, 0xF7BE, 0xF7BE, 0xF7BE, 0x04A6, 0x37CD, 0x37CD, 0x04A6, 0xF7BE, 0xF1A6, 0xF1A6, 0xB0C4, 0xF7BE,
    0x04A6, 0x37CD, 0x9FCE, 0x04A6, White, 0x04A6, 0x37CD, 0x37CD, 0x04A6, 0xF7BE, 0xF7BE, 0xF7BE, 0xF7BE, 0xF7BE,
    0x04A6, 0x37CD, 0x37CD, 0x04A6, White, 0x04A6, 0x37CD, 0x9FCE, 0x04A6, White, 0x04A6, 0x37CD, 0x9FCE, 0x04A6,
    0x04A6, 0x37CD, 0x37CD, 0x04A6, 0x04A6, 0x37CD, 0x37CD, 0x37CD, 0x04A6, 0x04A6, 0x04A6, 0x37CD, 0x9FCE, 0x04A6,
    White, 0x04A6, 0x04A6, 0x37CD, 0x37CD, 0x37CD, 0x37CD, 0x37CD, 0x37CD, 0x37CD, 0x04A6, 0x04A6, 0x04A6, White,
    White, White, White, White, White, 0x04A6, 0x37CD, 0x37CD, 0x04A6, White, White, White, White, White,
    White, White, White, White, White, 0x04A6, 0x04A6, 0x04A6, 0x04A6, White, White, White, White, White
};
static const uint16_t dyno_sprite[DYNO_dim * DYNO_dim] = {
    White, White, White, White, White, 0x10A9, 0x10A9, 0x10A9, 0x10A9, 0x10A9, 0x10A9, White,
    White, White, White, White, 0x10A9, 0x65BF, 0x65BF, 0x65BF, 0x65BF, 0x65BF, 0x249C, 0x10A9,
    White, White, White, White, 0x10A9, 0x65BF, 0x65BF, 0x0843, 0x0843, 0x249C, 0x249C, 0x10A9,
    White, White, White, White, 0x10A9, 0x65BF, 0x65BF, 0xE73F, 0x0843, 0x249C, 0x249C, 0x10A9,
    White, White, White, White, 0x10A9, 0x249C, 0x249C, 0x249C, 0x249C, 0x249C, 0x10A9, White,
    White, White, White, White, 0x10A9, 0x249C, 0x249C, 0x249C, 0x249C, 0x249C, 0x249C, 0x10A9,
    0x10A9, White, White, White, 0x10A9, 0x249C, 0x249C, 0x10A9, 0x10A9, 0x10A9, 0x10A9, White,
    0x10A9, 0x249C, White, 0x10A9, 0x249C, 0x249C, 0x249C, 0x249C, 0x9E9F, White, White, White,
    0x10A9, 0x249C, 0x249C, 0x249C, 0x249C, 0x249C, 0x249C, 0x249C, 0x9E9F, White, White, White,
    White, 0x10A9, 0x249C, 0x249C, 0x249C, 0x249C, 0x249C, 0x9E9F, 0x10A9, White, White, White,
    White, White, 0x10A9, 0x10A9, 0x249C, 0x10A9, 0x249C, 0x10A9, White, White, White, White,
    White, White, White, 0x10A9, 0x10A9, White, 0x10A9, 0x10A9, White, White, White, White
};
static const uint16_t leaf_sprite[LEAF_dim * LEAF_dim] = {
    White, White, White, 0xB9A2, 0xB9A2, 0xB9A2, White,
    White, White, 0xB9A2, 0xFE45, 0xFE45, 0xFE45, 0xB9A2,
    White, 0xB9A2, 0xFE45, 0xFE45, 0xD365, 0xB9A2, 0xB9A2,
    0xB9A2, 0xFE45, 0xD365, 0xFE45, 0xB9A2, 0xB9A2, 0xB9A2,
    0xB9A2, 0xB9A2, 0xD365, 0xD365, 0xB9A2, 0xB9A2, White,
    0xB9A2, 0xD365, 0xB9A2, 0xB9A2, 0xB9A2, White, White,
    0x6A03, 0xB9A2, 0xB9A2, White, White, White, White
};

//-----------SEZIONE 05 - CIRCULAR BUFFER DEGLI OSTACOLI------------

// implement a circular buffer for the obtsacles

struct element obstacles[MAX_obstacles];
uint8_t head = 0;
uint8_t tail = 0;
uint8_t count = 0;


uint8_t is_empty(void){
	if(count == 0)
		return 1;
	return 0;
}

uint8_t is_full(void){
	if(count == MAX_obstacles){
		return 1;
	}
	return 0;
}


uint8_t add_obstacles(struct element *obj){
	if(!is_full()){
		obstacles[tail] = *obj;
		tail++;
		if(tail >= MAX_obstacles) tail = 0;
		count++;
		return 1;
	}
	return 0;
}

uint8_t rem_obstacles(void){
	if(!is_empty()){
		head++;
		if(head >= MAX_obstacles) head = 0;
		count--;
		return 1;
	}
	return 0;
}

//-----------SEZIONE 06 - GENERAZIONE PSEUDOCASUALE (LFSR)------------

static uint16_t lfsr = 0xACE1u;


// gen the randon number based on lfsr method
uint16_t random_number(void){
	uint16_t bit;

	bit = ( (lfsr >> 0)^
			(lfsr >> 2)^
			(lfsr >> 3)^
			(lfsr >> 5)) & 1u;

	lfsr = (lfsr >> 1) | (bit << 15);
	return lfsr;
			
}

//done by AI
uint16_t random_gap(void){
	return MIN_gap + random_number() % (MAX_gap - MIN_gap + 1);
}

//pick the type of the obstacle
uint16_t random_obstacles(){
	return random_number() % 2;
}

//-----------SEZIONE 07 - GENERAZIONE DEGLI OSTACOLI------------

uint16_t next_gap = MIN_gap;

uint8_t generate_obstacles(void){
	if(is_full()) return 0;

	struct element obj;
	if(random_obstacles()){//cactus
		obj.x = 239;//limite destro e piano piano lo faccio entrare a schermo
		obj.y = GROUND_y - CACTUS_dim * SPRITE_SCALE;
		obj.height = CACTUS_dim;
		obj.width = CACTUS_dim;
		obj.mx = cactus_sprite;

	}else{//leaf
		obj.x = 239;//limite destro e piano piano lo faccio entrare a schermo
		obj.y = GROUND_y - LEAF_dim * SPRITE_SCALE;
		obj.height = LEAF_dim;
		obj.width = LEAF_dim;
		obj.mx = leaf_sprite;
	}

	return add_obstacles(&obj);
}

void update_generation(void) {
	uint8_t last;
	int16_t gap;

	 if (is_full())
		 return;

	 if (is_empty()) {
		 if (generate_obstacles())
			 next_gap = random_gap();
		 return;
	 }
	last = (tail + MAX_obstacles - 1) % MAX_obstacles;
	gap = 239 - (obstacles[last].x +
	obstacles[last].width * SPRITE_SCALE);

	if (gap >= next_gap) {
		if (generate_obstacles())
			 next_gap = random_gap();
	}
}

//-----------SEZIONE 08 - MOVIMENTO, COLLISIONI E PUNTEGGIO (TODO)------------

// TODO: refresh_pos, check_impact (AABB + pixel collision), update_score.
// Original unfinished functions excluded from this first board test.


void update_stats(void){
	for(int i = 0; i < 10; i++){
		if(best_score[i] == score) return;
		if(best_score[i] > score){
			continue;
		}else{
		for(int j = 9; j > i; j--){
			 best_score[j] = best_score[j-1];
		}
		best_score[i] = score;
		return;
		}
	}
}

uint8_t speed = DEFAULT_speed; //pixel per tick

//check if dyno jump the curr obstacle 
void update_score(struct element *obj, int16_t old_right) {

	    int16_t new_right = obj->x + obj->width * SPRITE_SCALE;

		    if (old_right > dyno.x && new_right <= dyno.x)
				        score += 10 * multiplier;
}

void refresh_pos(){
	for(int i = 0; i < count; i++){
		int16_t idx = (head + i) % MAX_obstacles;
		int16_t old_right = obstacles[idx].x + obstacles[idx].width * SPRITE_SCALE;
		obstacles[idx].x -= speed;
		update_score(&obstacles[idx], old_right);
	}
	// se rispetto il gap può uscire un solo ostacolo per refresh, se fossero più di due significa che sarebbero sovraposti
	if (!is_empty() &&obstacles[head].x + obstacles[head].width * SPRITE_SCALE <= 0){
		    rem_obstacles();
	}
}

uint8_t check_collision(struct element *obj){
	int32_t x_dyno = dyno.x + (dyno.width * SPRITE_SCALE);
	if(x_dyno <= obj->x) //no collision: dyno too left
		return 0;

	int32_t y_dyno = dyno.y + (dyno.height * SPRITE_SCALE);
	if(y_dyno <= obj->y) //no collision: dyno too high
		return 0;

	int16_t x_obj = obj->x + obj->width * SPRITE_SCALE;
	if (x_obj <= dyno.x)//no collision: dyno too right
		    return 0;

// here we are in overlap case, need to check if no-white pixels touches
//define the region
	int16_t x_start = dyno.x > obj->x	? dyno.x : obj->x;
	int16_t y_start = dyno.y > obj->y	? dyno.y : obj->y;
	int16_t y_obj = obj->y + obj->height * SPRITE_SCALE;
	int16_t x_end = x_dyno < x_obj ? x_dyno : x_obj;
	int16_t y_end = y_dyno < y_obj ? y_dyno : y_obj;

	//find the collision
	for(int y = y_start; y < y_end; y++){
		for(int x = x_start; x < x_end; x++){
			
			//dyno coord
			int16_t row_dyno = (y - dyno.y) / SPRITE_SCALE;
			int16_t col_dyno = (x - dyno.x) / SPRITE_SCALE;
			
			//obj coord	
			int16_t row_obj = (y - obj->y) / SPRITE_SCALE;
			int16_t col_obj = (x - obj->x) / SPRITE_SCALE;
		
			//pixels color
			uint16_t color_dyno = dyno.mx[row_dyno * dyno.width + col_dyno];
			uint16_t color_obj = obj->mx[row_obj * obj->width + col_obj];
			
			//if both pixels are no white means dyno is touching something
			if(color_dyno != WHITE && color_obj != WHITE)
				return 1;//collision founded
		}
	}
	return 0;
}

// sort randomly a bonus and show in the screen, how many times bonus can appear depends on how often this fucion will be called
enum direction gen_bonus(){
	if(random_number() % 5 == 0){
		return 1 + random_number() % 5;
	}
	return NONE;
}

// fuction that calls the read_joystick, updare eventually the multyplier
void draw_bonus(enum direction dir);

void end_bonus(void){
	flag_bonus = 0;
	bonus_time = 0;
	last_bonus = 0;
	required_direction = NONE;
	draw_bonus(NONE);
}

void bonus(enum direction expected){
	enum direction selected = read_joystick();
	if(selected == NONE) return;

	if(selected == expected){
		if(multiplier < 3)
			multiplier++;
	}else{
		multiplier = 1;
	}
	end_bonus();
}

void start_bonus(void){
	required_direction = gen_bonus();
	if(required_direction != NONE){
		flag_bonus = 1;
		bonus_time = 0;
		draw_bonus(required_direction);
	}
}


//-----------SEZIONE 09 - SALTO E DOPPIO SALTO------------
enum jump_state{
	ON_GROUND, 
	ASCENDING, 
	DESCENDING
};

enum jump_state jump_state  = ON_GROUND;
uint8_t jump_count = 0;

uint16_t jump_distance = 0;
int16_t jump_start_height = 0;

// fuction calls by button
void jump(struct element *dyno){
    if(jump_count >= 2) return;

    jump_count++;
    jump_state = ASCENDING;
    jump_distance = 0;
    jump_start_height = GROUND_y - dyno->height * SPRITE_SCALE - dyno->y;
}


// fuction calls by timer
void update_jump(struct element *dyno){
    int32_t length, half, peak, delta, height;
    int16_t ground = GROUND_y - dyno->height * SPRITE_SCALE;

    if(jump_state == ON_GROUND) return;

    length = jump_count == 1 ? JUMP_length : DOUBLE_length;
    peak = jump_count == 1 ? JUMP_high : DOUBLE_high;
    half = length / 2;

    jump_distance += speed;

    if(jump_distance >= length){
        dyno->y = ground;
        jump_state = ON_GROUND;
        jump_count = 0;
        jump_distance = 0;
        jump_start_height = 0;
        return;
    }

    delta = (int32_t)jump_distance - half;

    if(delta < 0){
        height = peak - (peak - jump_start_height) *
                 delta * delta / (half * half);
        jump_state = ASCENDING;
    }else{
        height = peak - peak * delta * delta / (half * half);
        jump_state = DESCENDING;
    }

    dyno->y = ground - height;
}

//-----------SEZIONE 10 - RENDERING DEGLI SPRITE------------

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
        LCD_DrawLine(x0, row, x1, row, color);
}

// Draw an element at its existing coordinates, without modifying its matrix.
static void draw_sprite(const struct element *obj) {
    int i, j;
    uint16_t color;
    if (obj == NULL || obj->mx == NULL) return;
    for (i = 0; i < obj->height; i++) {
        for (j = 0; j < obj->width; j++) {
            color = obj->mx[i * obj->width + j];
            if (color != WHITE)
                draw_cell(obj->x + j * SPRITE_SCALE,
                          obj->y + i * SPRITE_SCALE, SPRITE_SCALE, color);
        }
    }
}



static struct element old_frame[MAX_obstacles + 1];
static uint8_t old_frame_count;

static uint8_t capture_frame(struct element *frame){
	uint8_t i;
	frame[0] = dyno;
	for(i = 0; i < count; i++)
		frame[i + 1] = obstacles[(head + i) % MAX_obstacles];
	return count + 1;
}

void save_frame(void){
	old_frame_count = capture_frame(old_frame);
}

// DONE BY AI
void draw_cactus(struct element *obj, int16_t x, int16_t y) {
    obj->x = x;
    obj->y = y;
    obj->height = CACTUS_dim;
    obj->width = CACTUS_dim;
    obj->mx = cactus_sprite;
    draw_sprite(obj);
}

// DONE BY AI
void draw_dyno(struct element *obj, int16_t x, int16_t y) {
    obj->x = x;
    obj->y = y;
    obj->height = DYNO_dim;
    obj->width = DYNO_dim;
    obj->mx = dyno_sprite;
    draw_sprite(obj);
}

// DONE BY AI
void draw_leaf(struct element *obj, int16_t x, int16_t y) {
    obj->x = x;
    obj->y = y;
    obj->height = LEAF_dim;
    obj->width = LEAF_dim;
    obj->mx = leaf_sprite;
    draw_sprite(obj);
}

// mustn't be a pop up but a little row in the sky
void draw_bonus(enum direction dir){
    static const uint16_t arrow[9] = {
        0x010, 0x038, 0x07C, 0x0FE, 0x1FF,
        0x038, 0x038, 0x038, 0x038
    };

    int row, col, x, y, visible;

    if(dir == NONE){
        draw_cell(106, 90, 27, White);
        return;
    }

    if(dir == CENTER){
        for(row = 0; row < 9; row++){
            for(col = 0; col < 9; col++){
                int r = (row-4)*(row-4) +
                        (col-4)*(col-4);

                if(r <= 19)
                    draw_cell(106 + col*3,
                              90 + row*3, 3,
                              r > 12 ? 0x19BB : 0x057F);
            }
        }

        GUI_Text(111, 95, (uint8_t *)"OK",
                 White, 0x057F);
        return;
    }

    for(row = 0; row < 9; row++){
        for(col = 0; col < 9; col++){
            x = col;
            y = row;
            visible = (arrow[row] & (1u << (8-col))) != 0;

            switch(dir){
                case DOWN: y = 8-row; break;
                case LEFT: x = row; y = 8-col; break;
                case RIGHT: x = 8-row; y = col; break;
                default: break;
            }

            if(visible)
                draw_cell(106 + x*3, 90 + y*3,
                          3, 0x057F);
        }
    }
}

static void compose_row(uint16_t *pixels, const struct element *frame,
                        uint8_t n, int y){
    int x, col, px, k, row, i;
    uint16_t color;
    const struct element *obj;

    for(x = 0; x < 240; x++)
        pixels[x] = White;

    for(i = 0; i < n; i++){
        obj = &frame[i];
        if(obj->mx == NULL || y < obj->y ||
           y >= obj->y + obj->height * SPRITE_SCALE)
            continue;

        row = (y - obj->y) / SPRITE_SCALE;

        for(col = 0; col < obj->width; col++){
            color = obj->mx[row * obj->width + col];
            if(color == White) continue;
            x = obj->x + col * SPRITE_SCALE;
            for(k = 0; k < SPRITE_SCALE; k++){
                px = x + k;
                if(px >= 0 && px < 240)
                    pixels[px] = color;
            }
        }
    }
}

void refresh_interface(void){
    static uint16_t old_row[240], new_row[240];
    struct element new_frame[MAX_obstacles + 1];
    uint8_t new_count = capture_frame(new_frame);
    int top = GROUND_y, bottom = 0;
    int i, y, x, start, edge;
    uint16_t color;

    for(i = 0; i < old_frame_count; i++){
        if(old_frame[i].y < top) top = old_frame[i].y;
        edge = old_frame[i].y + old_frame[i].height * SPRITE_SCALE;
        if(edge > bottom) bottom = edge;
    }
    for(i = 0; i < new_count; i++){
        if(new_frame[i].y < top) top = new_frame[i].y;
        edge = new_frame[i].y + new_frame[i].height * SPRITE_SCALE;
        if(edge > bottom) bottom = edge;
    }
    if(top < 0) top = 0;
    if(bottom > GROUND_y) bottom = GROUND_y;

    for(y = top; y < bottom; y++){
        compose_row(old_row, old_frame, old_frame_count, y);
        compose_row(new_row, new_frame, new_count, y);
        x = 0;
        while(x < 240){
            if(old_row[x] == new_row[x]){
                x++;
                continue;
            }
            start = x;
            color = new_row[x++];
            while(x < 240 && old_row[x] != new_row[x] &&
                  new_row[x] == color)
                x++;
            LCD_DrawLine(start, y, x - 1, y, color);
        }
    }
}


//-----------SEZIONE 11 - INTERFACCIA GRAFICA E GAME OVER------------

void draw_background(void) {
    LCD_Clear(White);
    LCD_DrawLine(0, GROUND_y, 239, GROUND_y, Black);
}

void draw_header(uint32_t time, uint32_t score) {
    char text[30];
    sprintf(text, "TIME: %lu   ", (unsigned long)time);
    GUI_Text(3, 5, (uint8_t *)text, Black, White);
    sprintf(text, "SCORE: %lu x%u   ",
             (unsigned long)score, (unsigned int)multiplier);
    GUI_Text(3, 23, (uint8_t *)text, Black, White);
    sprintf(text, "BEST: %lu   ", (unsigned long)best_score[0]);
    GUI_Text(3, 66, (uint8_t *)text, Black, White);
}

void draw_touch_button(uint16_t x, const char *label){
	    int len = 0;

		    while(label[len] != '\0') len++;

			    for(int y = 285; y <= 315; y++){
					        LCD_DrawLine(x, y, x + 111, y, 0x19BB);
							    }

				    GUI_Text(x + (112 - len * 8) / 2, 293,
							             (uint8_t *)label, White, 0x19BB);
}

void draw_footer(void){
	    draw_touch_button(4, "+10 SEC");
		    draw_touch_button(124, "STATS");
}

void show_stats(void){
	char text[30];
	LCD_Clear(White);
	GUI_Text(80, 10, (uint8_t *)"TOP 10", Black, White);
	for(int i = 0; i < 10; i++){
		sprintf(text, "%2d. %lu", i + 1,(unsigned long)best_score[i]);
		GUI_Text(45, 40 + i * 18,(uint8_t *)text, Black, White);
	}
	sprintf(text, "ADDED TIME: %lu s",(unsigned long)tot_added_time);
	GUI_Text(10, 245, (uint8_t *)text, Black, White);

	draw_touch_button(124, "BACK");
}


uint8_t read_touch(Coordinate *pos){
    static uint8_t pressed = 0;

    if(TP_INT_IN){
        pressed = 0;
        return 0;
    }

    if(gamestate == PAUSED || gamestate == GAMEOVER ||
       (gamestate == PLAYING && flag_pause)){
        pressed = 1;
        return 0;
    }

    if(pressed) return 0;

    if(!getDisplayPoint(pos, Read_Ads7846(), &matrix))
        return 0;

    pressed = 1;
    return 1;
}

void handle_touch(void){
    Coordinate pos;
    static GameState previous_state = READY;

    if(!read_touch(&pos)) return;

    if(gamestate == PAUSED || gamestate == GAMEOVER)
        return;

    if(pos.y < 285 || pos.y > 315)
        return;

    if(pos.x >= 4 && pos.x <= 115){
        if(gamestate == PLAYING){
            time += 10;
            tot_added_time += 10;
            draw_header(time, score);
        }
    }

    if(pos.x >= 124 && pos.x <= 235){
        if(gamestate == STATS){
            gamestate = previous_state;

            flag_start = flag_pause = flag_jump = 0;

            draw_background();
            draw_header(time, score);
            draw_footer();
            draw_sprite(&dyno);

            for(int i = 0; i < count; i++){
                draw_sprite(&obstacles[(head + i) % MAX_obstacles]);
            }

            if(flag_bonus)
                draw_bonus(required_direction);

            flag_start = flag_pause = flag_jump = 0;

            if(gamestate == PLAYING){
                GUI_Text(3, 48, (uint8_t *)"PLAYING", Black, White);
                enable_timer(0);
                enable_timer(1);
            }else{
                GUI_Text(3, 48, (uint8_t *)"READY - INT0", Black, White);
            }
        }else{
            previous_state = gamestate;
            disable_timer(0);
            disable_timer(1);
            gamestate = STATS;
            show_stats();
        }
    }
}

// DONE BY AI: title in a custom 5 x 7 pixel font + random message.
void draw_gameover(void) {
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

    static int last_choice = -1;

    int k, row, col;
    int choice = (random_number() ^
                  LPC_TIM0->TC ^
                  LPC_TIM1->TC) % 5;

    if(choice == last_choice)
        choice = (choice + 1 + random_number() % 4) % 5;

    last_choice = choice;

    LCD_Clear(White);

    for(k = 0; k < 9; k++){
        for(row = 0; row < 7; row++){
            for(col = 0; col < 5; col++){
                if(title[k][row] & (1u << (4-col)))
                    draw_cell(16 + (k*6+col)*4,
                              106 + row*4, 4, 0xC638);
            }
        }
    }

    for(k = 0; k < 9; k++){
        for(row = 0; row < 7; row++){
            for(col = 0; col < 5; col++){
                if(title[k][row] & (1u << (4-col)))
                    draw_cell(14 + (k*6+col)*4,
                              104 + row*4, 4,
                              k < 4 ? 0x19BB : 0xE986);
            }
        }
    }

    LCD_DrawLine(24, 94, 215, 94, 0xC638);
    LCD_DrawLine(24, 140, 215, 140, 0xC638);

    GUI_Text(12, 150,
             (uint8_t *)messages[choice][0],
             Black, White);

    if(messages[choice][1][0] != '\0')
        GUI_Text(12, 170,
                 (uint8_t *)messages[choice][1],
                 Black, White);
}



//reset all periphericals and global vars
void reset_game(void){
//resetting timer
	disable_timer(0);
	disable_timer(1);
	reset_timer(0);
	reset_timer(1);
	disable_timer(0);
	disable_timer(1);

	LPC_TIM0->IR = 1;
	LPC_TIM1->IR = 1;
	NVIC_ClearPendingIRQ(TIMER0_IRQn);
	NVIC_ClearPendingIRQ(TIMER1_IRQn);
//resetting game specs
	score = 0; 
	multiplier = 1;
	speed = DEFAULT_speed;
//resetting circular buffer vars
	head = tail = count = 0;
	next_gap = MIN_gap;
//resetting dyno dim
	dyno.x = 24;
	dyno.y = GROUND_y - DYNO_dim * SPRITE_SCALE;
//resetting jumping vars
	jump_count = 0;
	jump_state = ON_GROUND;
	jump_distance = 0;
	jump_start_height = 0;
//resetting bonus vars
	flag_bonus  = 0;
	bonus_time = 0;
	last_bonus = 0;
	required_direction = NONE;
// resetting state machine vars
	flag_start = flag_pause = flag_jump = 0;
	flag_tick = flag_second = 0;
	time = 10;
	gamestate = READY;
}

void SVC_Handler(void){
	update_stats();
	reset_game();
}


/*
TODO: as the obstacles array i can put an array called "struct element *some_aesteatic[]" to drow montain in the back,
clouds, sand and others...
 */

//-----------SEZIONE 12 - MAIN E GESTIONE DELLA PARTITA------------

int main(void) {
    SystemInit();
    LED_init();
    LCD_Initialization();
	TP_Init();
	LPC_GPIO2->FIODIR &= ~(1u << 13);
	TouchPanel_Calibrate();
	ADC_init();
	ADC_start_conversion();
    init_timer(0, 1000000); // refresh: 40 ms at PCLK = 25 MHz
    init_timer(1, 25000000); // seconds
    disable_timer(0);
    disable_timer(1);
    LED_Out(0x02);
	joystick_init();

    draw_background();
    draw_header(time, score);
    draw_footer();
    draw_dyno(&dyno, 24, GROUND_y - DYNO_dim * SPRITE_SCALE);
    GUI_Text(3, 48, (uint8_t *)"READY - INT0   ", Black, White);
    BUTTON_init();
	
	uint8_t gameover_drawn = 0;

    while (1) {
		handle_touch();
        switch (gamestate) {
            case READY:
                flag_pause = 0;
                flag_jump = 0;
                if (flag_start) {
                    flag_start = 0;
                    gamestate = PLAYING;
                    GUI_Text(3, 48, (uint8_t *)"PLAYING        ", Black, White);
                    enable_timer(0);
                    enable_timer(1);
                }
                break;

            case PLAYING:
                flag_start = 0;
                if (flag_pause) {
                    flag_pause = 0;
                    disable_timer(0);
                    disable_timer(1);
                    gamestate = PAUSED;
                    GUI_Text(3, 48, (uint8_t *)"PAUSED - KEY1  ", Black, White);
                    break;
                }

                if (flag_jump) {
                    flag_jump = 0;
                    jump(&dyno);
                }

                if (flag_tick) {
					uint32_t old_score = score;
                    uint8_t old_multiplier = multiplier;
                    flag_tick = 0;

					save_frame();
					speed = MIN_speed + AD_current * (MAX_speed -MIN_speed + 1) / 4096;
					ADC_start_conversion();
                    update_jump(&dyno);
					refresh_pos();

					if(!flag_bonus){
						update_generation();
					}else{
						bonus(required_direction);
					}
					for(uint8_t i = 0; i < count; i++){
						uint8_t idx = (head + i) % MAX_obstacles;
						if(check_collision(&obstacles[idx])){
							gamestate = GAMEOVER;
							break;
						}
					}
					if(gamestate == GAMEOVER) break;
                    refresh_interface();
                    if (score != old_score || multiplier != old_multiplier)
                        draw_header(time, score);
                }

                if (flag_second) {
                    flag_second = 0;
                    if (time > 0) time--;
                    if (time == 0) {
                        gamestate = GAMEOVER;
                    } else if (flag_bonus) {
                        bonus_time++;
                        if (bonus_time >= 5)
                            end_bonus();
                    } else {
                        if (last_bonus < 255)
                            last_bonus++;
                        start_bonus();
                    }
                    draw_header(time, score);
                }
                break;

            case PAUSED:
                flag_start = 0;
                flag_jump = 0;
                if (flag_pause) {
                    flag_pause = 0;
                    gamestate = PLAYING;
                    GUI_Text(3, 48, (uint8_t *)"PLAYING        ", Black, White);
                    enable_timer(0);
                    enable_timer(1);
                }
                break;

            case STATS:
                flag_start = flag_pause = flag_jump = 0;
                break;

            case GAMEOVER:
				if(!gameover_drawn){
					disable_timer(0);
					disable_timer(1);
					flag_start = 0;
					draw_gameover();
					gameover_drawn = 1;
				}
				if(flag_start){
					__asm volatile("svc #0" ::: "memory");

					gameover_drawn = 0;
					draw_background();
					draw_header(time, score);
					draw_footer();
					draw_dyno(&dyno, 24, GROUND_y - DYNO_dim * SPRITE_SCALE);					
					GUI_Text(3, 48, (uint8_t *)"READY - INT0   ", Black, White);
				}
				break;
        }
    }
}

/*********************************************************************************************************
      END FILE
*********************************************************************************************************/

