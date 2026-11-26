#include "game.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

int main() {

    GameState gs;

    srand((unsigned)time(NULL)); /*рандом */
    ui_init();

    for (;;){
        ui_clear();
        printf("\n  " C_BOLD C_CYAN "MAIN MENU" C_RESET "\n\n");
        const char *opts[] = { "New Game", "Load Game", "Exit" };
        int pick = ui_menu(opts, 3);

        if (pick == 0) {
            char name[32];
            screen_ask_name(name, sizeof(name));

            game_init(&gs);
            strcpy(gs.hero.name, name);

            story_prologue(&gs);
            first_act(&gs);
            world_run(&gs);
        } else if (pick == 1) {
            if (load_game(&gs) == 0) {
                world_run(&gs);
            } else {
                printf("\n  No save file found.\n");
                ui_pressAnykey();
            }
        } else {
            break;
        }
    }

    ui_shutdown();
    return 0;
}
