/* Space Invaders em C - logica do jogo (sem libc, sem float, sem malloc). */
#include "game.h"
#include "sprites.h"
#include "platform.h"

#define COLS 8
#define ROWS 5
#define CELL_W 15
#define CELL_H 10
#define ALIEN_W 11
#define ALIEN_H 8
#define HUD_H 10
#define SHIP_W 11
#define SHIP_H 6
#define SHIP_Y (SCREEN_H - 14)
#define GROUND_Y (SCREEN_H - 6)
#define SHIELDS 4
#define SH_W 22
#define SH_H 10
#define SH_Y (SCREEN_H - 34)
#define MAX_AB 3
#define MAX_FX 8
#define START_LIVES 3

typedef struct { int16_t x, y; uint8_t on; } Bullet;
typedef struct { int16_t x, y; uint8_t t; } Fx;

static uint8_t  state, anim, dir, prev_in;
static int      score, lives, level, alive_n, timer, move_t;
static int      gx, gy, px;
static uint8_t  alive[ROWS][COLS];
static uint8_t  shield[SHIELDS][SH_H][SH_W];
static Bullet   pb, ab[MAX_AB];
static Fx       fx[MAX_FX];
static uint32_t rng_s = 2463534242u;
static uint8_t  step_note;

static uint32_t rnd(void) { rng_s ^= rng_s << 13; rng_s ^= rng_s >> 17; rng_s ^= rng_s << 5; return rng_s; }

static const Sprite *alien_spr(int r) {
    int k = anim & 1;
    if (r == 0) return k ? &SPR_ALIEN_C1 : &SPR_ALIEN_C0;
    if (r < 3)  return k ? &SPR_ALIEN_B1 : &SPR_ALIEN_B0;
    return k ? &SPR_ALIEN_A1 : &SPR_ALIEN_A0;
}
static const uint8_t row_col[ROWS] = { COL_MAGENTA, COL_CYAN, COL_CYAN, COL_YELLOW, COL_YELLOW };
static const uint8_t row_pts[ROWS] = { 30, 20, 20, 10, 10 };

static void init_shields(void) {
    int s, y, x;
    for (s = 0; s < SHIELDS; s++)
        for (y = 0; y < SH_H; y++)
            for (x = 0; x < SH_W; x++) {
                uint8_t v = 1;
                if (y < 3 && (x < 3 - y || x >= SH_W - 3 + y)) v = 0;          /* cantos chanfrados */
                if (y >= SH_H - 4 && x >= 7 && x < SH_W - 7) v = 0;            /* arco inferior */
                shield[s][y][x] = v;
            }
}

static void init_wave(void) {
    int r, c;
    for (r = 0; r < ROWS; r++) for (c = 0; c < COLS; c++) alive[r][c] = 1;
    alive_n = ROWS * COLS;
    gx = 20; gy = HUD_H + 4 + ((level - 1 > 4 ? 4 : level - 1) * 4);
    dir = 1; move_t = 0; anim = 0;
    pb.on = 0;
    for (r = 0; r < MAX_AB; r++) ab[r].on = 0;
    for (r = 0; r < MAX_FX; r++) fx[r].t = 0;
    init_shields();
}

void game_init(void) {
    state = ST_TITLE; score = 0; lives = START_LIVES; level = 1;
    px = (SCREEN_W - SHIP_W) / 2; prev_in = 0; timer = 0;
    init_wave();
}

/* Procura pixel de escudo em (x,y); se houver, erode uma area 3x3 e retorna 1. */
static int shield_hit(int x, int y) {
    int s, sx, i, j;
    for (s = 0; s < SHIELDS; s++) {
        sx = 14 + s * 36;
        if (x < sx || x >= sx + SH_W || y < SH_Y || y >= SH_Y + SH_H) continue;
        if (!shield[s][y - SH_Y][x - sx]) continue;
        for (j = -1; j <= 1; j++) for (i = -1; i <= 1; i++) {
            int yy = y - SH_Y + j, xx = x - sx + i;
            if (yy >= 0 && yy < SH_H && xx >= 0 && xx < SH_W) shield[s][yy][xx] = 0;
        }
        return 1;
    }
    return 0;
}

static void add_fx(int x, int y) {
    int i;
    for (i = 0; i < MAX_FX; i++) if (!fx[i].t) { fx[i].x = x; fx[i].y = y; fx[i].t = 8; return; }
}

static int wave_interval(void) {
    int v = 2 + (alive_n * 18) / (ROWS * COLS);
    v -= (level - 1);
    return v < 2 ? 2 : v;
}

static void move_aliens(void) {
    int r, c, minc = COLS, maxc = -1, maxr = -1, left, right;
    static const int notes[4] = { 130, 110, 98, 87 };
    for (r = 0; r < ROWS; r++) for (c = 0; c < COLS; c++) if (alive[r][c]) {
        if (c < minc) minc = c;
        if (c > maxc) maxc = c;
        if (r > maxr) maxr = r;
    }
    if (maxc < 0) return;
    left = gx + minc * CELL_W; right = gx + maxc * CELL_W + ALIEN_W;
    anim ^= 1;
    plat_sound(notes[step_note++ & 3], 30);
    if ((dir && right + 2 >= SCREEN_W - 2) || (!dir && left - 2 <= 2)) { gy += 4; dir ^= 1; }
    else gx += dir ? 2 : -2;
    if (gy + maxr * CELL_H + ALIEN_H >= SHIP_Y) { lives = 0; state = ST_OVER; timer = 0; plat_sound(120, 400); }
}

static void alien_fire(void) {
    int i, c, r, odds = 40 - level * 3;
    if (odds < 12) odds = 12;
    if ((int)(rnd() % (uint32_t)odds) != 0) return;
    for (i = 0; i < MAX_AB; i++) if (!ab[i].on) {
        c = (int)(rnd() % COLS);
        for (r = ROWS - 1; r >= 0; r--) if (alive[r][c]) {
            ab[i].x = gx + c * CELL_W + ALIEN_W / 2; ab[i].y = gy + r * CELL_H + ALIEN_H; ab[i].on = 1;
            return;
        }
        return;
    }
}

static void update_bullets(void) {
    int i, r, c, k;
    if (pb.on) {
        pb.y -= 4;
        if (pb.y < HUD_H) pb.on = 0;
        for (k = 0; pb.on && k < 4; k++) if (shield_hit(pb.x, pb.y + k)) pb.on = 0;
        for (r = 0; pb.on && r < ROWS; r++) for (c = 0; pb.on && c < COLS; c++) if (alive[r][c]) {
            int ax = gx + c * CELL_W, ay = gy + r * CELL_H;
            if (pb.x >= ax && pb.x < ax + ALIEN_W && pb.y < ay + ALIEN_H && pb.y + 4 > ay) {
                alive[r][c] = 0; alive_n--; score += row_pts[r]; pb.on = 0;
                add_fx(ax, ay); plat_sound(220, 80);
            }
        }
    }
    for (i = 0; i < MAX_AB; i++) if (ab[i].on) {
        ab[i].y += 2;
        if (ab[i].y >= GROUND_Y) { ab[i].on = 0; continue; }
        for (k = 3; ab[i].on && k >= 0; k--) if (shield_hit(ab[i].x, ab[i].y + k)) ab[i].on = 0;
        if (ab[i].on && ab[i].x >= px && ab[i].x < px + SHIP_W && ab[i].y + 4 > SHIP_Y && ab[i].y < SHIP_Y + SHIP_H) {
            ab[i].on = 0; lives--; state = ST_HIT; timer = 60;
            add_fx(px, SHIP_Y - 2); plat_sound(150, 300);
        }
    }
}

void game_frame(uint8_t in) {
    uint8_t pressed = (uint8_t)(in & ~prev_in);
    int i;
    prev_in = in;
    for (i = 0; i < MAX_FX; i++) if (fx[i].t) fx[i].t--;
    rnd();
    switch (state) {
    case ST_TITLE:
        if (pressed & IN_FIRE) { state = ST_PLAY; plat_sound(660, 80); }
        break;
    case ST_PLAY:
        if (in & IN_LEFT)  px -= 2;
        if (in & IN_RIGHT) px += 2;
        if (px < 2) px = 2;
        if (px > SCREEN_W - SHIP_W - 2) px = SCREEN_W - SHIP_W - 2;
        if ((pressed & IN_FIRE) && !pb.on) { pb.x = px + SHIP_W / 2; pb.y = SHIP_Y - 4; pb.on = 1; plat_sound(880, 40); }
        if (++move_t >= wave_interval()) { move_t = 0; move_aliens(); }
        if (state != ST_PLAY) break;
        alien_fire();
        update_bullets();
        if (state == ST_PLAY && alive_n == 0) { state = ST_NEXT; timer = 60; plat_sound(1000, 150); }
        break;
    case ST_HIT:
        if (--timer <= 0) {
            if (lives <= 0) { state = ST_OVER; timer = 0; }
            else { for (i = 0; i < MAX_AB; i++) ab[i].on = 0; pb.on = 0; state = ST_PLAY; }
        }
        break;
    case ST_NEXT:
        if (--timer <= 0) { level++; init_wave(); state = ST_PLAY; }
        break;
    case ST_OVER:
        if (++timer > 30 && (pressed & IN_FIRE)) game_init();
        break;
    }
}

/* ---------- desenho ---------- */
static void draw_sprite(const Sprite *s, int x, int y, uint8_t col) {
    int r, c, st;
    for (r = 0; r < s->h; r++) {
        uint16_t b = s->rows[r];
        c = 0;
        while (c < s->w) {
            if (b & (1u << (s->w - 1 - c))) {
                st = c;
                while (c < s->w && (b & (1u << (s->w - 1 - c)))) c++;
                plat_fill_rect(x + st, y + r, c - st, 1, col);
            } else c++;
        }
    }
}

static const uint16_t font[10] = { 0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF };
static void draw_num(int n, int x, int y, int digits, uint8_t col) {
    int d, r, c;
    for (d = digits - 1; d >= 0; d--) {
        uint16_t g = font[n % 10]; n /= 10;
        for (r = 0; r < 5; r++) for (c = 0; c < 3; c++)
            if (g & (1u << (14 - r * 3 - c))) plat_fill_rect(x + d * 4 + c, y + r, 1, 1, col);
    }
}

void game_draw(void) {
    int r, c, i, s, x, y;
    plat_fill_rect(0, 0, SCREEN_W, SCREEN_H, COL_BG);
    draw_num(score, 2, 2, 5, COL_WHITE);
    draw_num(level, SCREEN_W / 2 - 2, 2, 1, COL_GRAY);
    for (i = 0; i < lives; i++) draw_sprite(&SPR_SHIP, SCREEN_W - 13 * (i + 1), 2, COL_GREEN);
    plat_fill_rect(0, HUD_H - 1, SCREEN_W, 1, COL_GRAY);
    plat_fill_rect(0, GROUND_Y, SCREEN_W, 1, COL_GREEN);

    if (state == ST_TITLE) {
        draw_sprite(&SPR_ALIEN_C0, 40, 30, COL_MAGENTA);
        draw_sprite(&SPR_ALIEN_B0, 74, 30, COL_CYAN);
        draw_sprite(&SPR_ALIEN_A0, 108, 30, COL_YELLOW);
        if ((timer++ >> 4) & 1) plat_fill_rect(SCREEN_W / 2 - 6, 70, 12, 3, COL_WHITE);
        draw_sprite(&SPR_SHIP, (SCREEN_W - SHIP_W) / 2, SHIP_Y, COL_GREEN);
        return;
    }
    for (r = 0; r < ROWS; r++) for (c = 0; c < COLS; c++) if (alive[r][c])
        draw_sprite(alien_spr(r), gx + c * CELL_W, gy + r * CELL_H, row_col[r]);
    for (s = 0; s < SHIELDS; s++) for (y = 0; y < SH_H; y++) for (x = 0; x < SH_W; x++)
        if (shield[s][y][x]) plat_fill_rect(14 + s * 36 + x, SH_Y + y, 1, 1, COL_GREEN);
    if (!(state == ST_HIT && (timer & 4))) draw_sprite(&SPR_SHIP, px, SHIP_Y, state == ST_OVER ? COL_RED : COL_GREEN);
    if (pb.on) plat_fill_rect(pb.x, pb.y, 1, 4, COL_WHITE);
    for (i = 0; i < MAX_AB; i++) if (ab[i].on) plat_fill_rect(ab[i].x, ab[i].y, 1, 4, COL_RED);
    for (i = 0; i < MAX_FX; i++) if (fx[i].t) draw_sprite(&SPR_BOOM, fx[i].x, fx[i].y, COL_WHITE);
    if (state == ST_OVER) draw_num(score, SCREEN_W / 2 - 10, SCREEN_H / 2, 5, COL_RED);
}

int game_score(void)  { return score; }
int game_state(void)  { return state; }
int game_lives(void)  { return lives; }
int game_level(void)  { return level; }
int game_aliens(void) { return alive_n; }
