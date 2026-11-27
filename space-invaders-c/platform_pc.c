/* Backend de teste no PC: framebuffer em memoria + dump ASCII. */
#include <stdio.h>
#include "platform.h"
#include "sprites.h"

#define SHIELD_W 22
#define SHIELD_H 10

uint8_t fbuf[SCREEN_H][SCREEN_W];
int snd_count;

static const uint16_t digit_font[10] = {
    0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9,
    0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF
};

void plat_init(void) {}
void plat_fill_rect(int x, int y, int w, int h, uint8_t c) {
    int i, j;
    for (j = y; j < y + h; j++) for (i = x; i < x + w; i++)
        if (i >= 0 && i < SCREEN_W && j >= 0 && j < SCREEN_H) fbuf[j][i] = c;
}
static void draw_mask(const Sprite *sprite, int x, int y, uint8_t color) {
    int row, col;
    for (row = 0; row < sprite->h; row++) {
        for (col = 0; col < sprite->w; col++) {
            if (sprite->rows[row] & (1u << (sprite->w - 1 - col)))
                plat_fill_rect(x + col, y + row, 1, 1, color);
        }
    }
}
void plat_draw_sprite(uint8_t id, int x, int y) {
    const Sprite *sprite = 0;
    uint8_t color = COL_WHITE;
    int digit, row, col, solid;

    switch (id) {
    case PLAT_SPRITE_ALIEN_C0_MAGENTA: sprite = &SPR_ALIEN_C0; color = COL_MAGENTA; break;
    case PLAT_SPRITE_ALIEN_C1_MAGENTA: sprite = &SPR_ALIEN_C1; color = COL_MAGENTA; break;
    case PLAT_SPRITE_ALIEN_B0_CYAN: sprite = &SPR_ALIEN_B0; color = COL_CYAN; break;
    case PLAT_SPRITE_ALIEN_B1_CYAN: sprite = &SPR_ALIEN_B1; color = COL_CYAN; break;
    case PLAT_SPRITE_ALIEN_A0_YELLOW: sprite = &SPR_ALIEN_A0; color = COL_YELLOW; break;
    case PLAT_SPRITE_ALIEN_A1_YELLOW: sprite = &SPR_ALIEN_A1; color = COL_YELLOW; break;
    case PLAT_SPRITE_SHIP_GREEN: sprite = &SPR_SHIP; color = COL_GREEN; break;
    case PLAT_SPRITE_SHIP_RED: sprite = &SPR_SHIP; color = COL_RED; break;
    case PLAT_SPRITE_EXPLOSION_WHITE: sprite = &SPR_BOOM; color = COL_WHITE; break;
    case PLAT_SPRITE_PLAYER_BULLET_WHITE:
        plat_fill_rect(x, y, 1, 4, COL_WHITE);
        return;
    case PLAT_SPRITE_ALIEN_BULLET_RED:
        plat_fill_rect(x, y, 1, 4, COL_RED);
        return;
    case PLAT_SPRITE_SHIELD_GREEN:
        for (row = 0; row < SHIELD_H; row++) {
            for (col = 0; col < SHIELD_W; col++) {
                solid = 1;
                if (row < 3 && (col < 3 - row || col >= SHIELD_W - 3 + row)) solid = 0;
                if (row >= SHIELD_H - 4 && col >= 7 && col < SHIELD_W - 7) solid = 0;
                if (solid) plat_fill_rect(x + col, y + row, 1, 1, COL_GREEN);
            }
        }
        return;
    default:
        if (id >= PLAT_SPRITE_DIGIT_WHITE_0 && id < PLAT_SPRITE_DIGIT_WHITE_0 + 10) {
            digit = id - PLAT_SPRITE_DIGIT_WHITE_0; color = COL_WHITE;
        } else if (id >= PLAT_SPRITE_DIGIT_GRAY_0 && id < PLAT_SPRITE_DIGIT_GRAY_0 + 10) {
            digit = id - PLAT_SPRITE_DIGIT_GRAY_0; color = COL_GRAY;
        } else if (id >= PLAT_SPRITE_DIGIT_RED_0 && id < PLAT_SPRITE_DIGIT_RED_0 + 10) {
            digit = id - PLAT_SPRITE_DIGIT_RED_0; color = COL_RED;
        } else {
            return;
        }
        for (row = 0; row < 5; row++) {
            for (col = 0; col < 3; col++) {
                if (digit_font[digit] & (1u << (14 - row * 3 - col)))
                    plat_fill_rect(x + col, y + row, 1, 1, color);
            }
        }
        return;
    }
    draw_mask(sprite, x, y, color);
}
void plat_present(void) {}
uint8_t plat_input(void) { return 0; }
void plat_sound(int f, int ms) { (void)f; (void)ms; snd_count++; }
void plat_wait_frame(void) {}
void dump_ascii(void) {
    static const char ch[8] = " #GRYCMg";
    int x, y;
    for (y = 0; y < SCREEN_H; y += 2) {
        for (x = 0; x < SCREEN_W; x += 2) {
            uint8_t v = fbuf[y][x] ? fbuf[y][x] : fbuf[y+1][x] ? fbuf[y+1][x] : fbuf[y][x+1] ? fbuf[y][x+1] : fbuf[y+1][x+1];
            putchar(ch[v]);
        }
        putchar('\n');
    }
}
