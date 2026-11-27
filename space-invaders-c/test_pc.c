#include <stdio.h>
#include <assert.h>
#include "game.h"
#include "platform.h"
extern int snd_count; void dump_ascii(void);
static void run(int frames, int (*script)(int)) {
    int f; for (f = 0; f < frames; f++) { game_frame((uint8_t)script(f)); game_draw(); plat_present(); }
}
static int bot(int f) { /* anda de um lado ao outro atirando */
    int in = ((f / 40) & 1) ? IN_LEFT : IN_RIGHT;
    if ((f % 6) < 3) in |= IN_FIRE; return in; }
static int idle(int f) { return (f == 2 || f == 3) ? IN_FIRE : 0; }
int main(void) {
    game_init(); assert(game_state() == ST_TITLE);
    run(5, idle); assert(game_state() == ST_PLAY);
    run(900, bot);
    printf("Bot: score=%d vidas=%d nivel=%d aliens=%d estado=%d sons=%d\n",
           game_score(), game_lives(), game_level(), game_aliens(), game_state(), snd_count);
    assert(game_score() > 0 && game_aliens() < 40);
    dump_ascii();
    game_init(); run(5, idle);
    run(6000, idle);                     /* sem jogar: deve perder */
    printf("Parado: estado=%d (4 = fim de jogo) vidas=%d\n", game_state(), game_lives());
    assert(game_state() == ST_OVER);
    puts("OK");
    return 0;
}
