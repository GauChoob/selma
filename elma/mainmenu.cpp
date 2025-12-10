#include "mainmenu.h"
#include "besttime.h"
#include "dialog.h"
#include "dialog32.h"
#include "edituj.h"
#include "kozos.h"
#include "lejatszo.h"
#include "load.h"
#include "menukep.h"
#include "options.h"
#include "play.h"
#include "recorder.h"
#include "teljes.h"
#include "topol.h"
#include "valaszt2.h"
#include "w_dd.h"
#include "w_k.h"
#include "w_v.h"
#include "all.h"

// Return true if text1 should appear first
// Does a case-insensitive compare
// If identical, instead does a case-sensitive compare
bool strcmpi_custom(const char* text1, const char* text2) {
    bool capital_letter_priority_1 = false;
    bool capital_letter_priority_2 = false;
    while (1) {
        char c1 = *text1;
        char c2 = *text2;
        if (!c1 && !c2) {
            return !capital_letter_priority_1;
        }
        if (!c1) {
            return true;
        }
        if (!c2) {
            return false;
        }
        if (c1 >= 'a') {
            c1 -= 'a' - 'A';
        }
        if (c2 >= 'a') {
            c2 -= 'a' - 'A';
        }
        if (c1 == c2) {
            if (!capital_letter_priority_2 && !capital_letter_priority_1) {
                if (*text2 > *text1) {
                    capital_letter_priority_2 = true;
                }
                if (*text2 < *text1) {
                    capital_letter_priority_1 = true;
                }
            }
        } else if (c1 < c2) {
            return true;
        } else if (c2 < c1) {
            return false;
        }

        text1++;
        text2++;
    }
}

void menu_replay() {
    strcpy(NavigatorEntries[0], "Randomizer");

    // Populate the list of replays
    char filename[20];
    bool done = find_first("rec\\*.rec", filename);
    int filecount = 1;
    while (!done && filecount < NavigatorEntriesMax) {
        char* entry = NavigatorEntries[filecount];
        strcpy(entry, filename);

        int i = 0;
        while (entry[i] != '.') {
            if (!entry[i]) {
                internal_error("menu_replay no extension found: ", entry);
            }
            i++;
        }
        entry[i] = 0;

        done = find_next(filename);
        filecount++;
        if (filecount >= NavigatorEntriesMax - 4) {
            done = true;
        }
    }
    find_close();

    if (filecount < 2) {
        return;
    }

    // Sort replay names
    for (int i = 0; i < filecount + 1; i++) {
        for (int j = 1; j < filecount - 1; j++) {
            if (strcmpi_custom(NavigatorEntries[j + 1], NavigatorEntries[j])) {
                char tmp[100];
                strcpy(tmp, NavigatorEntries[j]);
                strcpy(NavigatorEntries[j], NavigatorEntries[j + 1]);
                strcpy(NavigatorEntries[j + 1], tmp);
            }
        }
    }

    navigator nav;
    nav.selected_index = 0;
    nav.max_visible_entries = NAVIGATOR_DEFAULT_VISIBLE_ENTRIES;
    nav.x1 = NAVIGATOR_DEFAULT_X1;
    nav.y1 = NAVIGATOR_DEFAULT_Y1;
    nav.dy = NAVIGATOR_DEFAULT_DY;
    nav.enable_esc = true;
    strcpy(nav.title, "Select replay file!");
    nav.setup(filecount, 0);

    while (true) {
        int choice = nav.navigate();

        if (choice < 0) {
            return;
        }
        if (choice == 0) {
            // Randomizer
            int prev_random_index = -1;
            int prev_prev_random_index = -1;
            while (true) {
                // Choose a random replay that isn't one of the previous two watched replays
                int random_index = rand() % (filecount - 1);
                while ((random_index == prev_random_index && filecount > 2) ||
                       (random_index == prev_prev_random_index && filecount > 3)) {
                    random_index = rand() % (filecount - 1);
                }
                prev_prev_random_index = prev_random_index;
                prev_random_index = random_index;

                // Load the replay
                char tmp[30];
                strcpy(tmp, NavigatorEntries[random_index + 1]);
                strcat(tmp, ".REC");
                Pmenupal->set();
                loading_screen();
                int level_id = load_replays(tmp, false);
                if (access_topol(Prec1->levelname) != 0) {
                    int k = menu_dialog("Cannot find the lev file that corresponds", "to the record file!", tmp,
                                        Prec1->levelname);
                    if (k == KEY_ESC) {
                        return;
                    }
                } else {
                    load_level_play(Prec1->levelname);
                    if (Ptop->level_id != level_id) {
                        int k = menu_dialog("The level file has changed since the", "saving of the record file!", tmp,
                                            Prec1->levelname);
                        if (k == KEY_ESC) {
                            return;
                        }
                    } else {
                        Prec1->rewind();
                        Prec2->rewind();
                        if (replay_loop(Prec1->levelname, false)) {
                            break;
                        }
                    }
                }
            }
        } else {
            char tmp[30];
            strcpy(tmp, NavigatorEntries[choice]);
            strcat(tmp, ".REC");
            loading_screen();
            int level_id = load_replays(tmp, false);

            if (NavigatorCtrlAltPressed) {
                int framecount = Prec1->framecount;
                if (Multirec && Prec2->framecount > framecount) {
                    framecount = Prec2->framecount;
                }
                // Convert from frames to hundredths of a second
                int centiseconds =
                    -(int)(-3.3333333333333 * framecount) - 2; // -3.3333333333333 ~= -100/REPLAY_FRAMERATE
                if (centiseconds < 1) {
                    centiseconds = 1;
                }
                char timetxt[25];
                centiseconds_to_string(centiseconds, timetxt, false);
                strcat(timetxt, "    +- 0.01 sec");
                menu_dialog(tmp, "The time of this replay file is:", timetxt);
                continue;
            } else {
                if (access_topol(Prec1->levelname) != 0) {
                    menu_dialog("Cannot find the lev file that corresponds", "to the record file!", tmp,
                                Prec1->levelname);
                } else {
                    load_level_play(Prec1->levelname);
                    if (Ptop->level_id != level_id) {
                        menu_dialog("The level file has changed since the", "saving of the record file!", tmp,
                                    Prec1->levelname);
                    } else {
                        replay_from_file(Prec1->levelname);
                    }
                }
            }
        }
        Pmenupal->set();
    }
}

static void demo() {
    int demo_filecount = 3;
    char demo_filenames[14][14] = {"demor1.rec", "demor2.rec", "demor3.rec"};
    int prev_random_index = -1;

    while (1) {
        int random_index = rand() % demo_filecount;
        while (random_index == prev_random_index) {
            random_index = rand() % demo_filecount;
        }
        prev_random_index = random_index;
        loading_screen();
        int level_id = load_replays(demo_filenames[random_index], true);
        if (access_topol(Prec1->levelname) != 0) {
            internal_error("demo file not found");
        }
        load_level_play(Prec1->levelname);
        if (Ptop->level_id != level_id) {
            internal_error("demo level id does not match");
        }
        Prec1->rewind();
        Prec2->rewind();
        if (replay_loop(Prec1->levelname, false)) {
            Pmenupal->set();
            return;
        }
        Pmenupal->set();
    }
}

// Exit
static void menu_prompt_exit() {
    navigator nav;
    nav.selected_index = 0;
    nav.max_visible_entries = 6;
    nav.x1 = 300;
    nav.y1 = 200;
    nav.dy = 40;
    nav.title_y = 50;
    nav.enable_esc = false;
    strcpy(nav.title, "Do you want to quit?");

    strcpy(NavigatorEntries[0], "Yes");
    strcpy(NavigatorEntries[1], "No");

    nav.setup(2, 0);

    int choice = nav.navigate();
    if (choice == 0) {
        State->reload_toptens();
        State->save();
        State->write_stats();
        menu_exit();
    }
}

void mainmenu() {
    Pmenupal->set();

    navigator nav;
    nav.selected_index = 0;
    nav.max_visible_entries = 7;
    nav.x1 = 200;
    nav.y1 = 100;
    nav.dy = 50;
    nav.enable_esc = true;
    strcpy(nav.title, "Main Menu");

    strcpy(NavigatorEntries[0], "Play");
    strcpy(NavigatorEntries[1], "Replay");
    strcpy(NavigatorEntries[2], "Demo");
    strcpy(NavigatorEntries[3], "Options");
    strcpy(NavigatorEntries[4], "Help");
    strcpy(NavigatorEntries[5], "Best Times");
    strcpy(NavigatorEntries[6], "Editor");
    nav.setup(7, 0);

    while (true) {
        int choice = nav.navigate();
        if (choice == 0) {
            menu_play();
        }
        if (choice == 1) {
            menu_replay();
        }
        if (choice == 2) {
            demo();
        }
        if (choice == 3) {
            menu_options();
        }
        if (choice == 4) {
            menu_help();
        }
        if (choice == 5) {
            menu_besttimes_choose_single_or_multi();
        }
        if (choice == 6) {
            InEditor = true;
            editor();
            InEditor = false;
            Pmenupal->set();
        }
        if (choice == -1) {
            menu_prompt_exit();
        }
    }
}