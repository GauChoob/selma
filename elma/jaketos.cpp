#include "jaketos.h"
#include "mainmenu.h"
#include "menukep.h"
#include "state.h"
#include "teljes.h"
#include "valaszt2.h"
#include "w_k.h"
#include "w_v.h"
#include "all.h"

// Player

static const int PlayerNameMaxLength = 8;

// Prompt for a new player name. Return true if name successfully selected
static bool menu_prompt_player_name(char* playername, bool should_return) {
    menu men;
    int i = 0;
    empty_keypress_buffer();
    bool needs_update = true;
    playername[0] = 0;
    while (true) {
        while (keypress_in_buffer()) {
            int c = get_keypress();
            if (c == KEY_ESC) {
                if (should_return) {
                    return false;
                }
                menu_exit();
            } else if (c == KEY_ENTER) {
                if (i > 0) {
                    return true;
                }
            } else if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
                if (i >= PlayerNameMaxLength) {
                    continue;
                }
                playername[i] = c;
                playername[i + 1] = 0;
                i++;
                needs_update = true;
            }
            if (c == KEY_BACKSPACE) {
                if (i > 0) {
                    i--;
                    needs_update = true;
                    playername[i] = 0;
                }
            }
        }
        if (needs_update) {
            needs_update = false;
            men.clear();
            playername[i] = '_';
            playername[i + 1] = 0;
            men.add_line_centered(playername, SCREEN_WIDTH / 2, 240);
            playername[i] = 0;
            men.add_line_centered("Please enter your name:", SCREEN_WIDTH / 2, 180);
        }
        men.render();
    }
}

// Create a new player, then either go to the mainmenu or return, based on should_return
void menu_create_player(bool change_player1, bool should_return) {
    if (State->playercount >= MAX_PLAYERCOUNT - 1) {
        external_error("Sorry, no more players can get onto the list!");
    }
    if (MAX_PLAYERCOUNT > NavigatorEntriesMax) {
        internal_error("MAX_PLAYERCOUNT > NavigatorEntriesMax!");
    }

    if (menu_prompt_player_name(State->players[int(State->playercount)].name, should_return)) {
        if (change_player1) {
            strcpy(State->player1, State->players[int(State->playercount)].name);
            State->playercount++;
            if (State->playercount == 1) {
                strcpy(State->player2, State->player1);
            }
        } else {
            strcpy(State->player2, State->players[int(State->playercount)].name);
            State->playercount++;
            if (State->playercount == 1) {
                strcpy(State->player1, State->player2);
            }
        }
    } else {
        should_return = true;
    }

    if (State->playercount == 0) {
        menu_exit();
    }

    if (should_return) {
        return;
    }

    mainmenu();
}

// Choose the current player (or delete with Ctrl+Alt+Enter)
// Go to mainmenu or return based on should_return
void menu_choose_player(bool change_player1, bool should_return) {
    navigator* pnav = new navigator(); // We allocate so we can delete even if the function doesn't return
    char* playername = change_player1 ? State->player1 : State->player2;
    pnav->max_visible_entries = NAVIGATOR_DEFAULT_VISIBLE_ENTRIES;
    pnav->x1 = NAVIGATOR_DEFAULT_X1;
    pnav->y1 = NAVIGATOR_DEFAULT_Y1;
    pnav->dy = NAVIGATOR_DEFAULT_DY;
    pnav->enable_esc = true;
    strcpy(pnav->title, "Choose Player");
    strcpy(NavigatorEntries[0], "Create New Player");
    pnav->selected_index = 0;
    for (int i = 0; i < State->playercount; i++) {
        if (strlen(State->players[i].name) > NAVIGATOR_ENTRY_TEXT_LENGTH) {
            internal_error("Player name exceeds array length!");
        }
        // Copy player name entry into list
        strcpy(NavigatorEntries[i + 1], State->players[i].name);
        // Select current player
        if (strcmp(playername, State->players[i].name) == 0) {
            pnav->selected_index = i + 1;
        }
    }

    // Set up navigator
    pnav->setup(State->playercount + 1, 0);
    int choice = pnav->navigate();

    // Destruct navigator
    delete pnav;

    if (choice < 0) {
        if (should_return) {
            return;
        }
        menu_exit();
    }
    if (choice == 0) {
        menu_create_player(change_player1, should_return);
        return;
    }

    if (NavigatorCtrlAltPressed && should_return) {
        // Ctrl+Alt+Select -> Delete player
        if (State->playercount > 1) {
            int delete_target = choice - 1;
            char* playername = State->players[delete_target].name;
            bool match1 = false;
            if (strcmp(State->player1, playername) == 0) {
                match1 = true;
            }
            bool match2 = false;
            if (strcmp(State->player2, playername) == 0) {
                match2 = true;
            }

            for (int i = delete_target; i < State->playercount - 1; i++) {
                State->players[i] = State->players[i + 1];
            }

            State->playercount--;

            // If removed player was A or B, assign them to the first remaining player
            if (match1) {
                strcpy(State->player1, State->players[0].name);
            }
            if (match2) {
                strcpy(State->player2, State->players[0].name);
            }
        }
        return;
    } else {
        // Select player
        if (change_player1) {
            strcpy(State->player1, State->players[choice - 1].name);
        } else {
            strcpy(State->player2, State->players[choice - 1].name);
        }
        if (should_return) {
            return;
        }
        mainmenu();
    }
}
