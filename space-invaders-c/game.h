#ifndef GAME_H
#define GAME_H
#include <stdint.h>
enum { ST_TITLE, ST_PLAY, ST_HIT, ST_NEXT, ST_OVER };
void game_init(void);
void game_frame(uint8_t input);   /* logica de 1 quadro */
void game_draw(void);             /* desenha o quadro atual */
int  game_score(void);
int  game_state(void);
int  game_lives(void);
int  game_level(void);
int  game_aliens(void);
#endif
