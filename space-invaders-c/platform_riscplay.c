/* Backend for the Riscplay Studio DRV32 platform. */
#include "platform.h"
#include "console.h"
#include "generated_assets.h"
#include "riscplay_audio.h"

#define RISCPLAY_SCREEN_W 320
#define RISCPLAY_SCREEN_H 180
#define GAME_SCALE_NUM 3
#define GAME_SCALE_DEN 2
#define GAME_W ((SCREEN_W * GAME_SCALE_NUM) / GAME_SCALE_DEN)
#define GAME_H ((SCREEN_H * GAME_SCALE_NUM) / GAME_SCALE_DEN)
#define GAME_X ((RISCPLAY_SCREEN_W - GAME_W) / 2)
#define GAME_Y ((RISCPLAY_SCREEN_H - GAME_H) / 2)
#define SPRITE_ID 2u
#define INVALID_ADDRESS 0xFFFFFFFFu
#define SFX_VOLUME 15u

typedef struct {
    uint32_t palette;
    uint32_t pixels;
    uint16_t width;
    uint16_t height;
} PixelAsset;

static const PixelAsset sprites[PLAT_SPRITE_COUNT] = {
    [PLAT_SPRITE_ALIEN_C0_MAGENTA] = { SPRITE_ALIEN_C0_MAGENTA_PALETTE_ADDR, SPRITE_ALIEN_C0_MAGENTA_ADDR, SPRITE_ALIEN_C0_MAGENTA_WIDTH, SPRITE_ALIEN_C0_MAGENTA_HEIGHT },
    [PLAT_SPRITE_ALIEN_C1_MAGENTA] = { SPRITE_ALIEN_C1_MAGENTA_PALETTE_ADDR, SPRITE_ALIEN_C1_MAGENTA_ADDR, SPRITE_ALIEN_C1_MAGENTA_WIDTH, SPRITE_ALIEN_C1_MAGENTA_HEIGHT },
    [PLAT_SPRITE_ALIEN_B0_CYAN] = { SPRITE_ALIEN_B0_CYAN_PALETTE_ADDR, SPRITE_ALIEN_B0_CYAN_ADDR, SPRITE_ALIEN_B0_CYAN_WIDTH, SPRITE_ALIEN_B0_CYAN_HEIGHT },
    [PLAT_SPRITE_ALIEN_B1_CYAN] = { SPRITE_ALIEN_B1_CYAN_PALETTE_ADDR, SPRITE_ALIEN_B1_CYAN_ADDR, SPRITE_ALIEN_B1_CYAN_WIDTH, SPRITE_ALIEN_B1_CYAN_HEIGHT },
    [PLAT_SPRITE_ALIEN_A0_YELLOW] = { SPRITE_ALIEN_A0_YELLOW_PALETTE_ADDR, SPRITE_ALIEN_A0_YELLOW_ADDR, SPRITE_ALIEN_A0_YELLOW_WIDTH, SPRITE_ALIEN_A0_YELLOW_HEIGHT },
    [PLAT_SPRITE_ALIEN_A1_YELLOW] = { SPRITE_ALIEN_A1_YELLOW_PALETTE_ADDR, SPRITE_ALIEN_A1_YELLOW_ADDR, SPRITE_ALIEN_A1_YELLOW_WIDTH, SPRITE_ALIEN_A1_YELLOW_HEIGHT },
    [PLAT_SPRITE_SHIP_GREEN] = { SPRITE_SHIP_GREEN_PALETTE_ADDR, SPRITE_SHIP_GREEN_ADDR, SPRITE_SHIP_GREEN_WIDTH, SPRITE_SHIP_GREEN_HEIGHT },
    [PLAT_SPRITE_SHIP_RED] = { SPRITE_SHIP_RED_PALETTE_ADDR, SPRITE_SHIP_RED_ADDR, SPRITE_SHIP_RED_WIDTH, SPRITE_SHIP_RED_HEIGHT },
    [PLAT_SPRITE_EXPLOSION_WHITE] = { SPRITE_EXPLOSION_WHITE_PALETTE_ADDR, SPRITE_EXPLOSION_WHITE_ADDR, SPRITE_EXPLOSION_WHITE_WIDTH, SPRITE_EXPLOSION_WHITE_HEIGHT },
    [PLAT_SPRITE_DIGIT_WHITE_0] = { DIGIT_WHITE_0_PALETTE_ADDR, DIGIT_WHITE_0_ADDR, DIGIT_WHITE_0_WIDTH, DIGIT_WHITE_0_HEIGHT },
    [PLAT_SPRITE_DIGIT_WHITE_0 + 1] = { DIGIT_WHITE_1_PALETTE_ADDR, DIGIT_WHITE_1_ADDR, DIGIT_WHITE_1_WIDTH, DIGIT_WHITE_1_HEIGHT },
    [PLAT_SPRITE_DIGIT_WHITE_0 + 2] = { DIGIT_WHITE_2_PALETTE_ADDR, DIGIT_WHITE_2_ADDR, DIGIT_WHITE_2_WIDTH, DIGIT_WHITE_2_HEIGHT },
    [PLAT_SPRITE_DIGIT_WHITE_0 + 3] = { DIGIT_WHITE_3_PALETTE_ADDR, DIGIT_WHITE_3_ADDR, DIGIT_WHITE_3_WIDTH, DIGIT_WHITE_3_HEIGHT },
    [PLAT_SPRITE_DIGIT_WHITE_0 + 4] = { DIGIT_WHITE_4_PALETTE_ADDR, DIGIT_WHITE_4_ADDR, DIGIT_WHITE_4_WIDTH, DIGIT_WHITE_4_HEIGHT },
    [PLAT_SPRITE_DIGIT_WHITE_0 + 5] = { DIGIT_WHITE_5_PALETTE_ADDR, DIGIT_WHITE_5_ADDR, DIGIT_WHITE_5_WIDTH, DIGIT_WHITE_5_HEIGHT },
    [PLAT_SPRITE_DIGIT_WHITE_0 + 6] = { DIGIT_WHITE_6_PALETTE_ADDR, DIGIT_WHITE_6_ADDR, DIGIT_WHITE_6_WIDTH, DIGIT_WHITE_6_HEIGHT },
    [PLAT_SPRITE_DIGIT_WHITE_0 + 7] = { DIGIT_WHITE_7_PALETTE_ADDR, DIGIT_WHITE_7_ADDR, DIGIT_WHITE_7_WIDTH, DIGIT_WHITE_7_HEIGHT },
    [PLAT_SPRITE_DIGIT_WHITE_0 + 8] = { DIGIT_WHITE_8_PALETTE_ADDR, DIGIT_WHITE_8_ADDR, DIGIT_WHITE_8_WIDTH, DIGIT_WHITE_8_HEIGHT },
    [PLAT_SPRITE_DIGIT_WHITE_0 + 9] = { DIGIT_WHITE_9_PALETTE_ADDR, DIGIT_WHITE_9_ADDR, DIGIT_WHITE_9_WIDTH, DIGIT_WHITE_9_HEIGHT },
    [PLAT_SPRITE_DIGIT_GRAY_0] = { DIGIT_GRAY_0_PALETTE_ADDR, DIGIT_GRAY_0_ADDR, DIGIT_GRAY_0_WIDTH, DIGIT_GRAY_0_HEIGHT },
    [PLAT_SPRITE_DIGIT_GRAY_0 + 1] = { DIGIT_GRAY_1_PALETTE_ADDR, DIGIT_GRAY_1_ADDR, DIGIT_GRAY_1_WIDTH, DIGIT_GRAY_1_HEIGHT },
    [PLAT_SPRITE_DIGIT_GRAY_0 + 2] = { DIGIT_GRAY_2_PALETTE_ADDR, DIGIT_GRAY_2_ADDR, DIGIT_GRAY_2_WIDTH, DIGIT_GRAY_2_HEIGHT },
    [PLAT_SPRITE_DIGIT_GRAY_0 + 3] = { DIGIT_GRAY_3_PALETTE_ADDR, DIGIT_GRAY_3_ADDR, DIGIT_GRAY_3_WIDTH, DIGIT_GRAY_3_HEIGHT },
    [PLAT_SPRITE_DIGIT_GRAY_0 + 4] = { DIGIT_GRAY_4_PALETTE_ADDR, DIGIT_GRAY_4_ADDR, DIGIT_GRAY_4_WIDTH, DIGIT_GRAY_4_HEIGHT },
    [PLAT_SPRITE_DIGIT_GRAY_0 + 5] = { DIGIT_GRAY_5_PALETTE_ADDR, DIGIT_GRAY_5_ADDR, DIGIT_GRAY_5_WIDTH, DIGIT_GRAY_5_HEIGHT },
    [PLAT_SPRITE_DIGIT_GRAY_0 + 6] = { DIGIT_GRAY_6_PALETTE_ADDR, DIGIT_GRAY_6_ADDR, DIGIT_GRAY_6_WIDTH, DIGIT_GRAY_6_HEIGHT },
    [PLAT_SPRITE_DIGIT_GRAY_0 + 7] = { DIGIT_GRAY_7_PALETTE_ADDR, DIGIT_GRAY_7_ADDR, DIGIT_GRAY_7_WIDTH, DIGIT_GRAY_7_HEIGHT },
    [PLAT_SPRITE_DIGIT_GRAY_0 + 8] = { DIGIT_GRAY_8_PALETTE_ADDR, DIGIT_GRAY_8_ADDR, DIGIT_GRAY_8_WIDTH, DIGIT_GRAY_8_HEIGHT },
    [PLAT_SPRITE_DIGIT_GRAY_0 + 9] = { DIGIT_GRAY_9_PALETTE_ADDR, DIGIT_GRAY_9_ADDR, DIGIT_GRAY_9_WIDTH, DIGIT_GRAY_9_HEIGHT },
    [PLAT_SPRITE_DIGIT_RED_0] = { DIGIT_RED_0_PALETTE_ADDR, DIGIT_RED_0_ADDR, DIGIT_RED_0_WIDTH, DIGIT_RED_0_HEIGHT },
    [PLAT_SPRITE_DIGIT_RED_0 + 1] = { DIGIT_RED_1_PALETTE_ADDR, DIGIT_RED_1_ADDR, DIGIT_RED_1_WIDTH, DIGIT_RED_1_HEIGHT },
    [PLAT_SPRITE_DIGIT_RED_0 + 2] = { DIGIT_RED_2_PALETTE_ADDR, DIGIT_RED_2_ADDR, DIGIT_RED_2_WIDTH, DIGIT_RED_2_HEIGHT },
    [PLAT_SPRITE_DIGIT_RED_0 + 3] = { DIGIT_RED_3_PALETTE_ADDR, DIGIT_RED_3_ADDR, DIGIT_RED_3_WIDTH, DIGIT_RED_3_HEIGHT },
    [PLAT_SPRITE_DIGIT_RED_0 + 4] = { DIGIT_RED_4_PALETTE_ADDR, DIGIT_RED_4_ADDR, DIGIT_RED_4_WIDTH, DIGIT_RED_4_HEIGHT },
    [PLAT_SPRITE_DIGIT_RED_0 + 5] = { DIGIT_RED_5_PALETTE_ADDR, DIGIT_RED_5_ADDR, DIGIT_RED_5_WIDTH, DIGIT_RED_5_HEIGHT },
    [PLAT_SPRITE_DIGIT_RED_0 + 6] = { DIGIT_RED_6_PALETTE_ADDR, DIGIT_RED_6_ADDR, DIGIT_RED_6_WIDTH, DIGIT_RED_6_HEIGHT },
    [PLAT_SPRITE_DIGIT_RED_0 + 7] = { DIGIT_RED_7_PALETTE_ADDR, DIGIT_RED_7_ADDR, DIGIT_RED_7_WIDTH, DIGIT_RED_7_HEIGHT },
    [PLAT_SPRITE_DIGIT_RED_0 + 8] = { DIGIT_RED_8_PALETTE_ADDR, DIGIT_RED_8_ADDR, DIGIT_RED_8_WIDTH, DIGIT_RED_8_HEIGHT },
    [PLAT_SPRITE_DIGIT_RED_0 + 9] = { DIGIT_RED_9_PALETTE_ADDR, DIGIT_RED_9_ADDR, DIGIT_RED_9_WIDTH, DIGIT_RED_9_HEIGHT },
    [PLAT_SPRITE_SHIELD_GREEN] = { SHIELD_GREEN_PALETTE_ADDR, SHIELD_GREEN_ADDR, SHIELD_GREEN_WIDTH, SHIELD_GREEN_HEIGHT },
    [PLAT_SPRITE_PLAYER_BULLET_WHITE] = { PLAYER_BULLET_WHITE_PALETTE_ADDR, PLAYER_BULLET_WHITE_ADDR, PLAYER_BULLET_WHITE_WIDTH, PLAYER_BULLET_WHITE_HEIGHT },
    [PLAT_SPRITE_ALIEN_BULLET_RED] = { ALIEN_BULLET_RED_PALETTE_ADDR, ALIEN_BULLET_RED_ADDR, ALIEN_BULLET_RED_WIDTH, ALIEN_BULLET_RED_HEIGHT }
};

static const uint32_t framebuffers[2] = { 0xA080u, 0x18180u };
static unsigned backbuffer;
static uint32_t cached_palette = INVALID_ADDRESS;
static uint32_t cached_pixels = INVALID_ADDRESS;

#define MUSIC_NOTE(melody, bass) { { (melody), 0, (bass) }, 0, 2 }
static const rp_note_t soundtrack_notes[] = {
    MUSIC_NOTE(440, 110), MUSIC_NOTE(0, 110),   MUSIC_NOTE(659, 110), MUSIC_NOTE(880, 110),
    MUSIC_NOTE(784, 110), MUSIC_NOTE(659, 110), MUSIC_NOTE(587, 110), MUSIC_NOTE(0, 110),
    MUSIC_NOTE(523, 87),  MUSIC_NOTE(659, 87),  MUSIC_NOTE(784, 87),  MUSIC_NOTE(659, 87),
    MUSIC_NOTE(587, 87),  MUSIC_NOTE(523, 87),  MUSIC_NOTE(440, 87),  MUSIC_NOTE(0, 87),
    MUSIC_NOTE(440, 98),  MUSIC_NOTE(523, 98),  MUSIC_NOTE(659, 98),  MUSIC_NOTE(784, 98),
    MUSIC_NOTE(880, 98),  MUSIC_NOTE(784, 98),  MUSIC_NOTE(659, 98),  MUSIC_NOTE(0, 98),
    MUSIC_NOTE(587, 82),  MUSIC_NOTE(659, 82),  MUSIC_NOTE(784, 82),  MUSIC_NOTE(880, 82),
    MUSIC_NOTE(784, 82),  MUSIC_NOTE(659, 82),  MUSIC_NOTE(523, 82),  MUSIC_NOTE(0, 82)
};
static const rp_pattern_t soundtrack_patterns[] = {
    { soundtrack_notes, (uint16_t)(sizeof(soundtrack_notes) / sizeof(soundtrack_notes[0])) }
};
static const uint8_t soundtrack_order[] = { 0 };
static const rp_song_t soundtrack = {
    soundtrack_patterns,
    (uint16_t)(sizeof(soundtrack_patterns) / sizeof(soundtrack_patterns[0])),
    soundtrack_order,
    (uint16_t)(sizeof(soundtrack_order) / sizeof(soundtrack_order[0])),
    132,
    1
};
#undef MUSIC_NOTE

static int scale_coord(int value)
{
    return (value * GAME_SCALE_NUM) / GAME_SCALE_DEN;
}

static int pixel_asset(uint8_t color, PixelAsset *asset)
{
    switch (color) {
    case COL_BG:
        asset->palette = PIXEL_BG_PALETTE_ADDR;
        asset->pixels = PIXEL_STRIP_ADDR;
        return 1;
    case COL_WHITE:
        asset->palette = PIXEL_WHITE_PALETTE_ADDR;
        asset->pixels = PIXEL_STRIP_ADDR;
        return 1;
    case COL_GREEN:
        asset->palette = PIXEL_GREEN_PALETTE_ADDR;
        asset->pixels = PIXEL_STRIP_ADDR;
        return 1;
    case COL_RED:
        asset->palette = PIXEL_RED_PALETTE_ADDR;
        asset->pixels = PIXEL_STRIP_ADDR;
        return 1;
    case COL_YELLOW:
        asset->palette = PIXEL_YELLOW_PALETTE_ADDR;
        asset->pixels = PIXEL_STRIP_ADDR;
        return 1;
    case COL_CYAN:
        asset->palette = PIXEL_CYAN_PALETTE_ADDR;
        asset->pixels = PIXEL_STRIP_ADDR;
        return 1;
    case COL_MAGENTA:
        asset->palette = PIXEL_MAGENTA_PALETTE_ADDR;
        asset->pixels = PIXEL_STRIP_ADDR;
        return 1;
    case COL_GRAY:
        asset->palette = PIXEL_GRAY_PALETTE_ADDR;
        asset->pixels = PIXEL_STRIP_ADDR;
        return 1;
    default:
        return 0;
    }
}

void plat_init(void)
{
    backbuffer = 0;
    cached_palette = INVALID_ADDRESS;
    cached_pixels = INVALID_ADDRESS;
    riscplay_audio_init();
    riscplay_audio_all_off();
    riscplay_audio_play_song(&soundtrack);
    set_backgound(framebuffers[0], 0x0Du);
    set_backgound(framebuffers[1], 0x0Du);
    ppu_finished_all_operations();
    set_frame_buffer(framebuffers[0], 0);
}

void plat_fill_rect(int x, int y, int w, int h, uint8_t color)
{
    PixelAsset asset;
    int right, bottom, row, start, scaled_x, scaled_y, scaled_right, scaled_bottom;

    if (w <= 0 || h <= 0) return;
    if (x == 0 && y == 0 && w == SCREEN_W && h == SCREEN_H &&
        color == COL_BG) {
        set_backgound(framebuffers[backbuffer], 0x0Du);
        return;
    }
    if (!pixel_asset(color, &asset)) return;

    right = x + w;
    bottom = y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (right > SCREEN_W) right = SCREEN_W;
    if (bottom > SCREEN_H) bottom = SCREEN_H;
    if (x >= right || y >= bottom) return;
    scaled_x = scale_coord(x);
    scaled_y = scale_coord(y);
    scaled_right = scale_coord(right);
    scaled_bottom = scale_coord(bottom);

    if (asset.pixels != cached_pixels) {
        copy_sprite_from_sdram_to_buffer(asset.pixels, 127, 0);
        cached_pixels = asset.pixels;
    }
    if (asset.palette != cached_palette) {
        load_pallet_from_sdram(asset.palette);
        cached_palette = asset.palette;
    }

    for (row = scaled_y; row < scaled_bottom; ++row) {
        for (start = scaled_x; start < scaled_right; start += 127) {
            int width = scaled_right - start;
            if (width > 127) width = 127;
            render_sprite(SPRITE_ID, framebuffers[backbuffer], (uint32_t)width, 1,
                          GAME_X + start, GAME_Y + row, 0, 0);
        }
    }
}

void plat_draw_sprite(uint8_t sprite, int x, int y)
{
    const PixelAsset *asset;

    if (sprite >= PLAT_SPRITE_COUNT) return;
    asset = &sprites[sprite];
    if (!asset->width || !asset->height || asset->width > 127 || asset->height > 127) return;
    if (x >= SCREEN_W || y >= SCREEN_H || x < -127 || y < -127) return;
    if (asset->palette != cached_palette) {
        load_pallet_from_sdram(asset->palette);
        cached_palette = asset->palette;
    }
    if (asset->pixels != cached_pixels) {
        copy_sprite_from_sdram_to_buffer(asset->pixels,
            (uint32_t)asset->width * asset->height, 0);
        cached_pixels = asset->pixels;
    }
    render_sprite(SPRITE_ID, framebuffers[backbuffer], asset->width, asset->height,
                  GAME_X + scale_coord(x), GAME_Y + scale_coord(y), 0, 0);
}

void plat_present(void)
{
    ppu_finished_all_operations();
    set_frame_buffer(framebuffers[backbuffer], 0);
    backbuffer ^= 1u;
}

uint8_t plat_input(void)
{
    uint32_t buttons = get_ps2_controller_state();
    uint8_t input = 0;
    if (BUTTON_LEFT_PRESSED(buttons)) input |= IN_LEFT;
    if (BUTTON_RIGHT_PRESSED(buttons)) input |= IN_RIGHT;
    if (BUTTON_X_PRESSED(buttons)) input |= IN_FIRE;
    return input;
}

void plat_sound(int freq_hz, int ms)
{
    if (freq_hz <= 0 || ms <= 0) return;
    if (freq_hz > 20000) freq_hz = 20000;
    if (ms > 65535) ms = 65535;
    riscplay_audio_sfx_tone((uint16_t)freq_hz, (uint16_t)ms, SFX_VOLUME);
}

void plat_wait_frame(void)
{
    ppu_wait_nmi();
    riscplay_audio_update_ms(33);
}
