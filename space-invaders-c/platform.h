/* Camada de plataforma: e SO isto que precisa ser adaptado ao simulador. */
#ifndef PLATFORM_H
#define PLATFORM_H
#include <stdint.h>

#ifndef SCREEN_W
#define SCREEN_W 160
#endif
#ifndef SCREEN_H
#define SCREEN_H 120
#endif

enum { COL_BG, COL_WHITE, COL_GREEN, COL_RED, COL_YELLOW, COL_CYAN, COL_MAGENTA, COL_GRAY };
enum { IN_LEFT = 1, IN_RIGHT = 2, IN_FIRE = 4 };

enum {
    PLAT_SPRITE_ALIEN_C0_MAGENTA,
    PLAT_SPRITE_ALIEN_C1_MAGENTA,
    PLAT_SPRITE_ALIEN_B0_CYAN,
    PLAT_SPRITE_ALIEN_B1_CYAN,
    PLAT_SPRITE_ALIEN_A0_YELLOW,
    PLAT_SPRITE_ALIEN_A1_YELLOW,
    PLAT_SPRITE_SHIP_GREEN,
    PLAT_SPRITE_SHIP_RED,
    PLAT_SPRITE_EXPLOSION_WHITE,
    PLAT_SPRITE_DIGIT_WHITE_0,
    PLAT_SPRITE_DIGIT_GRAY_0 = PLAT_SPRITE_DIGIT_WHITE_0 + 10,
    PLAT_SPRITE_DIGIT_RED_0 = PLAT_SPRITE_DIGIT_GRAY_0 + 10,
    PLAT_SPRITE_SHIELD_GREEN = PLAT_SPRITE_DIGIT_RED_0 + 10,
    PLAT_SPRITE_PLAYER_BULLET_WHITE,
    PLAT_SPRITE_ALIEN_BULLET_RED,
    PLAT_SPRITE_COUNT
};

void    plat_init(void);
void    plat_fill_rect(int x, int y, int w, int h, uint8_t color); /* ja recortado pelo jogo nao e garantido */
void    plat_draw_sprite(uint8_t sprite, int x, int y);
void    plat_present(void);                 /* mostra o quadro */
uint8_t plat_input(void);                   /* mascara IN_* */
void    plat_sound(int freq_hz, int ms);    /* pode ser vazio */
void    plat_wait_frame(void);              /* ~30 quadros por segundo */
#endif
