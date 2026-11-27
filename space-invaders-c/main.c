#include "game.h"
#include "platform.h"
int main(void) {
    plat_init();
    game_init();
    for (;;) {
        game_frame(plat_input());
        game_draw();
        plat_present();
        plat_wait_frame();
    }
    return 0;
}
