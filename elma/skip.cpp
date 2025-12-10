#include "skip.h"
#include "menukep.h"
#include "state.h"
#include "w_k.h"
#include "w_v.h"
#include "all.h"

bool is_skippable(int internal_index) {
    int max_skips = 5;
    int player_index = get_player_index(State->player1);
    player* pplayer = &State->players[player_index];
    if (pplayer->levels_completed != internal_index) {
        internal_error("is_skippable pplayer->levels_completed != internal_index!");
    }
    int used_skips = 0;
    for (int i = 0; i < internal_index; i++) {
        if (pplayer->skipped[i]) {
            used_skips++;
        }
    }
    if (used_skips > max_skips) {
        internal_error("used_skips > max_skips!");
    }
    bool is_skippable = used_skips < max_skips;

    menu men;

    if (is_skippable) {
        int x0 = SCREEN_WIDTH / 2;
        int y0 = 150;
        int dy = 50;
        char tmp_number[10];
        itoa(max_skips, tmp_number, 10);
        char tmp[100] = "Number of skips allowed: ";
        strcat(tmp, tmp_number);
        men.add_line_centered(tmp, x0, y0);
        itoa(used_skips, tmp_number, 10);
        strcpy(tmp, "Number of skips so far:   ");
        strcat(tmp, tmp_number);
        men.add_line_centered(tmp, x0, y0 + dy);
        men.add_line_centered("Press a key to continue!", x0, y0 + 3 * dy);
    } else {
        int x0 = SCREEN_WIDTH / 2;
        int y0 = 100;
        int dy = 50;
        men.add_line_centered("You already have reached", x0, y0);
        men.add_line_centered("the maximum number of", x0, y0 + dy);

        char tmp_number[10];
        itoa(max_skips, tmp_number, 10);
        char tmp[100] = "skips allowed (";
        strcat(tmp, tmp_number);
        strcat(tmp, ")!");
        men.add_line_centered(tmp, x0, y0 + 2 * dy);
        men.add_line_centered("Fullfill a previously skipped", x0, y0 + 3 * dy);
        men.add_line_centered("internal_index to skip this internal_index!", x0, y0 + 4 * dy);
        men.add_line_centered("Press a key to continue!", x0, y0 + 6 * dy);
    }
    empty_keypress_buffer();
    while (true) {
        if (keypress_in_buffer()) {
            break;
        }
        men.render();
    }
    get_keypress();
    return is_skippable;
}
