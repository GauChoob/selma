#include "teljes.h"
#include "abc8.h"
#include "adatok.h"
#include "d_pic.h"
#include "edituj.h"
#include "golyutk.h"
#include "jaketos.h"
#include "menukep.h"
#include "pic8.h"
#include "recorder.h"
#include "state.h"
#include "valaszt2.h"
#include "w_dd.h"
#include "w_k.h"
#include "w_v.h"
#include "all.h"

// Dunno, some high-level stuff

// Unused, make a test player
void cheatplayer() {
    if (State->playercount != 0) {
        internal_error("cheatplayer requires a fresh state file (playercount)!");
    }

    State->playercount = 1;

    int completed_level_count = TotalLevelCount;
    completed_level_count = 40;

    player* pplayer = &State->players[0];
    pplayer->levels_completed = completed_level_count;
    strcpy(pplayer->name, "Cheat");
    pplayer->selected_level = 0;

    for (int i = 0; i < completed_level_count; i++) {
        topten* ptopten = &State->toptens[i].single;
        if (ptopten->timecount != 0) {
            internal_error("cheatplayer requires a fresh state file (timecount)!");
        }
        ptopten->timecount = 1;
        ptopten->times[0] = 180000;
    }
}

// Main entry point
void menu_intro() {
    State = new state();
    if (!State) {
        external_error("memory");
    }
    merge_states();

    init_physics_data();

    // Load intro.pcx and presumably patch the version number (TODO to verify)
    Pintro = new pic8("intro.pcx");
    blit8(Pintro, Pintro, 321, 420, 297, 420, 315, 441);
    blit8(Pintro, Pintro, 336, 420, 297, 420, 315, 441);
    blit8(Pintro, Pintro, 352, 432, 88, 458, 98, 468);
    create_transparency_data(Pintro);
    pic8* pintro = new pic8(SCREEN_WIDTH, SCREEN_HEIGHT);
    pintro->fill_box(BLACK_ROW_PALETTE_ID);
    blit8(pintro, Pintro, 0, 0); // TODO - adjust position of Pintro based on screen size

    // Display intro.pcx
    ddpal* pintropal = nullptr;
    pcxtopal("intro.pcx", &pintropal);
    pintropal->set();
    blit_front(pintro);
    delete pintropal;
    pintropal = nullptr;

    Pabc1 = new abc8("kisbetu1.abc");
    Pabc1->set_spacing(1);
    Pabc2 = new abc8("kisbetu2.abc");
    Pabc2->set_spacing(1);
    // Splice in the missing apostrophe character used in the editor without having to modify elma.res
    pic8* apostrophe = new pic8(2, 2);
    apostrophe->fill_box(0x3B); // Palette id of text in Pabc2
    Pabc2->add_codepoint('\'', -8, apostrophe);

    Prec1 = new recorder();
    Prec2 = new recorder();

    create_editor_palette();

    MouseX = 355;
    MouseY = 265;
    set_mouse_position(MouseX, MouseY);
    MouseX = 355;
    MouseY = 265;

    stopwatch_reset();

    while (true) {
        if (keypress_in_buffer()) {
            break;
        }
        blit_front(pintro);
    }
    get_keypress();
    delete pintro;

    Pmenupal->set();

    navigator_entries_init();

    // cheatplayer();

    // Create a new player or select a player
    if (State->playercount == 0) {
        menu_create_player(true, false);
    } else {
        menu_choose_player(true, false);
    }
    internal_error("menu_intro end");
}

// Quitting screen
void menu_exit() {
    WallsDisabled = true;
    menu men;
    men.add_line_centered("Thank you for registering the game!", SCREEN_WIDTH / 2, 220);
    men.add_line_centered("Please do not distribute!", SCREEN_WIDTH / 2, 300);
    double start_time = stopwatch_get();
    while (true) {
        men.render();

        // Disallow key inputs for a short delay
        double minimum_delay = 50;
        if (stopwatch_get() <= start_time + minimum_delay) {
            continue;
        }

        // Wait for key to exit
        if (keypress_in_buffer()) {
            int key = get_keypress();
            if (key == ' ' || key == KEY_ENTER || key == KEY_ESC) {
                do_exit();
            }
        }
    }
}

// Merge two top tens together
static void merge_toptens(topten* pstate, topten* pmerge, bool single) {

    // Best Times
    int times[2 * MAX_TIMES];
    // Kuskis
    char names1[2 * MAX_TIMES][MAX_PLAYERNAME_LENGTH + 1];
    char names2[2 * MAX_TIMES][MAX_PLAYERNAME_LENGTH + 1];
    // Whether the time comes from state.dat or merge.dat
    bool from_pmerge[2 * MAX_TIMES];

    int combined_count = pstate->timecount + pmerge->timecount;

    // state.dat: copy over the top ten data at position 0
    for (int i = 0; i < pstate->timecount; i++) {
        times[i] = pstate->times[i];
        from_pmerge[i] = false;
        strcpy(names1[i], pstate->names1[i]);
        if (single) {
            names2[i][0] = 0;
        } else {
            strcpy(names2[i], pstate->names2[i]);
        }
    }

    // merge.dat: copy over the top ten data, right after the state.dat times
    int offset = pstate->timecount;
    for (int i = 0; i < pmerge->timecount; i++) {
        times[i + offset] = pmerge->times[i];
        from_pmerge[i + offset] = true;
        strcpy(names1[i + offset], pmerge->names1[i]);
        if (single) {
            names2[i + offset][0] = 0;
        } else {
            strcpy(names2[i + offset], pmerge->names2[i]);
        }
        // OBJDIFF: insignificant - names1 and names2 are incremented at the end of the loop in reverse order
    }

    // Bubble sort:
    for (int pass = 0; pass < combined_count + 4; pass++) {
        for (int i = 0; i < combined_count - 1; i++) {
            int swap = 0;
            // First sort by time
            if (times[i] > times[i + 1]) {
                swap = 1;
            }
            if (times[i] == times[i + 1]) {
                // Then sort by name
                if (strcmp(names1[i], names1[i + 1]) == 0) {
                    if (strcmp(names2[i], names2[i + 1]) == 0) {
                        // Then prioritize state.dat over merge.dat (?shouldn't happen)
                        if (from_pmerge[i] != 0) {
                            if (from_pmerge[i + 1] == 0) {
                                swap = 1;
                            }
                        }
                    } else {
                        if (strcmp(names2[i], names2[i + 1]) > 0) {
                            swap = 1;
                        }
                    }
                } else {
                    if (strcmp(names1[i], names1[i + 1]) > 0) {
                        swap = 1;
                    }
                }
            }
            if (swap) {
                int tmp1 = times[i];
                times[i] = times[i + 1];
                times[i + 1] = tmp1;

                tmp1 = from_pmerge[i];
                from_pmerge[i] = from_pmerge[i + 1];
                from_pmerge[i + 1] = tmp1;

                char tmp2[16];
                strcpy(tmp2, names1[i]);
                strcpy(names1[i], names1[i + 1]);
                strcpy(names1[i + 1], tmp2);

                strcpy(tmp2, names2[i]);
                strcpy(names2[i], names2[i + 1]);
                strcpy(names2[i + 1], tmp2);
            }
        }
    }
    // Remove duplicates
    for (int pass = 0; pass < combined_count + 2; pass++) {
        for (int i = 0; i < combined_count - 1; ++i) {
            // If all the data is identical
            if (times[i] != times[i + 1]) {
                continue;
            }
            if (strcmp(names1[i], names1[i + 1]) != 0) {
                continue;
            }
            if (!single && strcmp(names2[i], names2[i + 1]) != 0) {
                continue;
            }
            // and also if the time comes from merge.dat
            if (from_pmerge[i + 1] == 0) {
                continue;
            }
            // Then delete this time
            for (int j = i + 1; j < combined_count - 1; ++j) {
                times[j] = times[j + 1];
                from_pmerge[j] = from_pmerge[j + 1];
                strcpy(names1[j], names1[j + 1]);
                strcpy(names2[j], names2[j + 1]);
            }
            combined_count--;
            break;
        }
    }

    if (combined_count > MAX_TIMES) {
        combined_count = MAX_TIMES;
    }

    // Clear the best times
    pstate->timecount = combined_count;
    for (int i = 0; i < MAX_TIMES; i++) {
        pstate->times[i] = -1;
        pstate->names1[i][0] = 0;
        pstate->names2[i][0] = 0;
    }

    // Write new data
    for (int i = 0; i < combined_count; ++i) {
        pstate->times[i] = times[i];
        strcpy(pstate->names1[i], names1[i]);
        strcpy(pstate->names2[i], names2[i]);
    }
}

// Try to merge merge.dat into state.dat
void merge_states() {
    char merge_dat[20] = "merge.dat";
    if (access(merge_dat, 0) != 0) {
        return;
    }
    state* merge = new state(merge_dat);
    if (!merge) {
        external_error("memory");
    }
    State->reload_toptens();
    for (int i = 0; i < MAX_LEVEL_COUNT; i++) {
        merge_toptens(&State->toptens[i].single, &merge->toptens[i].single, true);
        merge_toptens(&State->toptens[i].multi, &merge->toptens[i].multi, false);
    }
    delete merge;
    State->save();
}