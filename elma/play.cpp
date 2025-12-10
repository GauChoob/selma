#include "play.h"
#include "abc8.h"
#include "adatok.h"
#include "besttime.h"
#include "edituj.h"
#include "fogocska.h"
#include "lejatszo.h"
#include "load.h"
#include "menukep.h"
#include "pextmenu.h"
#include "pic8.h"
#include "recorder.h"
#include "skip.h"
#include "state.h"
#include "topol.h"
#include "valaszt2.h"
#include "w_dd.h"
#include "w_k.h"
#include "w_v.h"
#include "all.h"

static text_line ExtraTimeText[14];

// Prompt for replay filename and return 1 if enter, 0 if esc
static bool menu_prompt_replay_name(char* filename) {
    menu men;
    int i = 0;
    empty_keypress_buffer();
    bool rerender = true;
    filename[0] = 0;
    while (true) {
        while (keypress_in_buffer()) {
            int c = get_keypress();
            if (c == KEY_ESC) {
                return 0;
            }
            if (c == KEY_ENTER) {
                if (i > 0) {
                    return 1;
                }
            }
            if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
                if (i >= 8) {
                    continue;
                }
                filename[i] = c;
                filename[i + 1] = 0;
                i++;
                rerender = true;
            }
            if (c == KEY_BACKSPACE) {
                if (i > 0) {
                    i--;
                    rerender = true;
                    filename[i] = 0;
                }
            }
        }
        if (rerender) {
            rerender = false;
            men.clear();
            filename[i] = '_';
            filename[i + 1] = 0;
            men.add_line_centered(filename, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
            filename[i] = 0;
            men.add_line_centered("Please enter the filename:", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 60);
        }
        men.render();
    }
}

// Save replay
void saveplay(int level_id) {
    char tmp[20] = "";
    if (!menu_prompt_replay_name(tmp)) {
        return;
    }
    strcat(tmp, ".rec");
    save_replays(tmp, level_id, State->flag_tag);
}

// Update top ten and show finish message
// time_message = "You Failed to Finish! (A/B died first)" / "(A:/B:/null) 00:14:00 Best Time!/You Made the Top Ten!"
// Update top ten and save external level file but don't save internal state.dat
void update_top_ten(int time, char* time_message, int internal_index, const char* external_filename) {
    // Check if internal or external
    bool external_level = false;
    if (external_filename) {
        external_level = true;
    }
    time_message[0] = 0;

    if (time <= 0) {
        // Dead
        strcpy(time_message, CENTER_TEXT_PREFIX "You Failed to Finish!");
        if (WhoDiedFirst == 1) {
            strcat(time_message, "    (A died first)");
        }
        if (WhoDiedFirst == 2) {
            strcat(time_message, "    (B died first)");
        }
        return;
    }

    if (!external_level) {
        // Internal
        State->reload_toptens();
    }

    // Display finish time
    char tmp[10];
    centiseconds_to_string(time, tmp, false);
    if (Single) {
        sprintf(time_message, CENTER_TEXT_PREFIX "%s", tmp);
    } else {
        if (Player1GotFlower) {
            sprintf(time_message, CENTER_TEXT_PREFIX "A:   %s", tmp);
        } else {
            sprintf(time_message, CENTER_TEXT_PREFIX "B:   %s", tmp);
        }
    }

    // Grab top ten table
    topten_set* ptoptenset;
    if (external_level) {
        ptoptenset = &Ptop->toptens;
    } else {
        ptoptenset = &State->toptens[internal_index];
    }
    topten* ptopten = &ptoptenset->single;
    if (!Single) {
        ptopten = &ptoptenset->multi;
    }

    // Not in top ten?
    if (ptopten->timecount == MAX_TIMES && ptopten->times[MAX_TIMES - 1] < time) {
        return;
    }

    // Only time?
    if (ptopten->timecount == 0) {
        ptopten->timecount = 1;
        ptopten->times[0] = time;
        strcpy(ptopten->names1[0], State->player1);
        strcpy(ptopten->names2[0], State->player2);
        strcat(time_message, "     Best Time!");
        if (external_level) {
            Ptop->save_topten(external_filename);
        }
        return;
    }

    // Check if you have best time or not best time
    bool not_last = false;
    if (ptopten->times[unsigned(ptopten->timecount - 1)] > time) {
        not_last = true;
    }
    if (ptopten->times[0] > time) {
        strcat(time_message, "     Best Time!");
    } else {
        if (not_last) {
            strcat(time_message, "     You Made the Top Ten");
        }
    }

    // Add your time to the end of the best time list
    if (ptopten->timecount == MAX_TIMES) {
        ptopten->times[MAX_TIMES - 1] = time;
        strcpy(ptopten->names1[MAX_TIMES - 1], State->player1);
        strcpy(ptopten->names2[MAX_TIMES - 1], State->player2);
    } else {
        ptopten->times[ptopten->timecount] = time;
        strcpy(ptopten->names1[ptopten->timecount], State->player1);
        strcpy(ptopten->names2[ptopten->timecount], State->player2);
        ptopten->timecount++;
    }
    // Sort the best time list so you appear at the right position
    for (int i = 0; i < MAX_TIMES + 1; i++) {
        for (int j = 0; j < ptopten->timecount - 1; j++) {
            if (ptopten->times[j] > ptopten->times[j + 1]) {
                int tmp = ptopten->times[j];
                ptopten->times[j] = ptopten->times[j + 1];
                ptopten->times[j + 1] = tmp;

                char tmpname[MAX_PLAYERNAME_LENGTH + 1];
                strcpy(tmpname, ptopten->names1[j]);
                strcpy(ptopten->names1[j], ptopten->names1[j + 1]);
                strcpy(ptopten->names1[j + 1], tmpname);

                strcpy(tmpname, ptopten->names2[j]);
                strcpy(ptopten->names2[j], ptopten->names2[j + 1]);
                strcpy(ptopten->names2[j + 1], tmpname);
            }
        }
    }

    // Save external levels
    if (external_level) {
        Ptop->save_topten(external_filename);
    }
    return;
}

// Replay of last run
void replay_from_prec() {
    load_level_play(Prec1->levelname);
    bool reset_player_visibility = true;
    while (true) {
        Prec1->rewind();
        Prec2->rewind();
        if (replay_loop(Prec1->levelname, !reset_player_visibility)) {
            break;
        }
        reset_player_visibility = false;
    }
    if (Ptop->objects_flipped) {
        internal_error("replay_from_prec Ptop->kerekekfejjellefel!");
    }
}

// Replay from file
void replay_from_file(const char* filename) {
    bool reset_player_visibility = true;
    while (true) {
        Prec1->rewind();
        Prec2->rewind();
        if (replay_loop(filename, !reset_player_visibility)) {
            break;
        }
        if (Ptop->objects_flipped) {
            internal_error("replay_from_file Ptop->kerekekfejjellefel!");
        }
        reset_player_visibility = false;
    }
    if (Ptop->objects_flipped) {
        internal_error("replay_from_file Ptop->kerekekfejjellefel!");
    }
}

// Menu after playing a level
int menu_level(int internal_index, bool default_choice_is_play_next, const char* time_message,
               const char* external_filename) {
    // Check if external level
    bool external_level = false;
    if (external_filename) {
        external_level = true;
    }

    // Load players
    int p1 = get_player_index(State->player1);
    player* pplayer1 = &State->players[p1];
    char* playername1 = pplayer1->name;
    int p2 = get_player_index(State->player2);
    player* pplayer2 = &State->players[p2];
    char* playername2 = pplayer2->name;

    // Play Next, Skip Level, neither?
    bool show_play_next = false;
    bool show_skip_level = false;
    int default_choice = 0;
    if (Single && !external_level) {
        if (pplayer1->levels_completed > internal_index && internal_index < TotalLevelCount - 1) {
            show_play_next = true;
        }
        if (!show_play_next && internal_index < TotalLevelCount - 1) {
            show_skip_level = true;
        }

        if (default_choice_is_play_next) {
            default_choice = 1;
        }

        if (default_choice_is_play_next && !show_play_next) {
            internal_error("default_choice_is_play_next && !show_play_next!");
        }
        if (show_skip_level && show_play_next) {
            internal_error("show_skip_level && show_play_next!");
        }
    }
    // Total number of menu entries
    int menu_length = 4 + show_skip_level + show_play_next;

    while (true) {
        char title[100] = "";
        if (external_level) {
            // External level
            if (strlen(Ptop->levelname) > 50) {
                internal_error("67834767");
            }
            sprintf(title, "External: %s", Ptop->levelname);
            if (Pmenuabc->len(title) > SCREEN_WIDTH - 10) {
                sprintf(title, "Ext: %s", Ptop->levelname);
            }
        } else {
            // Internal level
            strcpy(title, "Level ");
            char tmp[10];
            itoa(internal_index + 1, tmp, 10);
            strcat(title, tmp);
            strcat(title, ": ");
            strcat(title, get_internal_levelname(internal_index));
        }

        if (!Single && FlagTag) {
            if (FlagTagAStarts) {
                sprintf(ExtraTimeText[0].text, CENTER_TEXT_PREFIX "A start with the flag next.");
            } else {
                sprintf(ExtraTimeText[0].text, CENTER_TEXT_PREFIX "B start with the flag next.");
            }
        } else {
            strcpy(ExtraTimeText[0].text, time_message);
        }
        ExtraTimeText[0].x = SCREEN_WIDTH / 2;
        ExtraTimeText[0].y = Single ? 370 : 314;

        int extra_time_text_length = 1;
        if (!Single) {
            // Show stats for each player (apple count +- flag tag time)
            int y1 = 380;
            int y2 = 415;

            int x = 0;
            if (!FlagTag) {
                x = 100;
            }
            bool long_name = false;
            if (Pmenuabc->len(playername1) > 160 || Pmenuabc->len(playername2) > 160) {
                long_name = true;
            }

            if (long_name) {
                sprintf(ExtraTimeText[1].text, "Player A: %s", playername1);
            } else {
                sprintf(ExtraTimeText[1].text, "Player A:     %s", playername1);
            }
            ExtraTimeText[1].x = x + 10;
            ExtraTimeText[1].y = y1;

            sprintf(ExtraTimeText[2].text, "%d", Pmot1->apple_count);
            ExtraTimeText[2].x = x + 380;
            ExtraTimeText[2].y = y1;

            if (FlagTag) {
                int time = (int)(FlagTimeA * 100.0 / (182.0 * 0.0024));
                centiseconds_to_string(time, ExtraTimeText[3].text, false);
                ExtraTimeText[3].x = x + 440;
                ExtraTimeText[3].y = y1;
            } else {
                strcpy(ExtraTimeText[3].text, " ");
                ExtraTimeText[3].x = x + 100;
                ExtraTimeText[3].y = 100;
            }

            if (long_name) {
                sprintf(ExtraTimeText[4].text, "Player B: %s", playername2);
            } else {
                sprintf(ExtraTimeText[4].text, "Player B:     %s", playername2);
            }
            ExtraTimeText[4].x = x + 10;
            ExtraTimeText[4].y = y2;

            sprintf(ExtraTimeText[5].text, "%d", Pmot2->apple_count);
            ExtraTimeText[5].x = x + 380;
            ExtraTimeText[5].y = y2;

            if (FlagTag) {
                int time = (int)(FlagTimeB * 100.0 / (182.0 * 0.0024));
                centiseconds_to_string(time, ExtraTimeText[6].text, false);
                ExtraTimeText[6].x = x + 440;
                ExtraTimeText[6].y = y2;
                extra_time_text_length = 7;
            } else {
                extra_time_text_length = 6;
            }

            if (long_name) {
                // Shift apple count and flag tag time right if the names are too long
                ExtraTimeText[2].x += 40;
                ExtraTimeText[3].x += 40;
                ExtraTimeText[5].x += 40;
                ExtraTimeText[6].x += 40;
            }
        }

        navigator nav;
        nav.selected_index = default_choice;
        nav.max_visible_entries = 6;
        nav.x1 = 230;
        nav.y1 = 110;
        nav.dy = 42;
        nav.enable_esc = true;
        strcpy(nav.title, title);

        if (show_play_next || show_skip_level) {
            strcpy(NavigatorEntries[0], "Play again");
            if (show_play_next) {
                strcpy(NavigatorEntries[1], "Play next");
            } else {
                strcpy(NavigatorEntries[1], "Skip level");
            }
            strcpy(NavigatorEntries[2], "Replay");
            strcpy(NavigatorEntries[3], "Save play");
            strcpy(NavigatorEntries[4], "Best times");
        } else {
            strcpy(NavigatorEntries[0], "Play again");
            strcpy(NavigatorEntries[1], "Replay");
            strcpy(NavigatorEntries[2], "Save play");
            strcpy(NavigatorEntries[3], "Best times");
        }

        nav.setup(menu_length, 0);

        int choice = nav.navigate(ExtraTimeText, extra_time_text_length);
        default_choice = choice;

        if (choice > 0 && !show_play_next && !show_skip_level) {
            choice++;
        }
        if (choice < 0) {
            return 0;
        }
        if (choice == 0) {
            return 1;
        }
        if (choice == 1) {
            if (!show_play_next && !show_skip_level) {
                internal_error("choice == 1 && (!show_play_next && !show_skip_level)!");
            }
            if (show_play_next) {
                return 2;
            }
            if (is_skippable(internal_index)) {
                return 3;
            }
        }
        if (choice == 2) {
            replay_from_prec();
            Pmenupal->set();
        }
        if (choice == 3) {
            if (internal_index != TotalLevelCount - 1) {
                saveplay(Ptop->level_id);
            }
        }
        if (choice == 4) {
            if (external_level) {
                menu_external_topten(Ptop, Single);
            } else {
                menu_internal_topten(internal_index, Single);
            }
        }
    }
}

void loading_screen() {
    if (Pintro) {
        // We know at this point we don't need Pintro anymore, so we delete it
        delete Pintro;
        Pintro = nullptr;
    }
    menu men;
    men.clear();
    men.add_line_centered("Loading", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 10);
    men.render(true);
}

// Play an internal level
static void playlevel(int internal_index) {
    int index = get_player_index(State->player1);
    player* pplayer = &State->players[index];
    while (true) {
        char filename[20];
        if (internal_index + 1 < 10) {
            sprintf(filename, "QWQUU00%d.LEV", internal_index + 1);
        } else if (internal_index + 1 < 100) {
            sprintf(filename, "QWQUU0%d.LEV", internal_index + 1);
        } else {
            sprintf(filename, "QWQUU%d.LEV", internal_index + 1);
        }

        loading_screen();

        load_level_play(filename);
        Prec1->erase(filename);
        Prec2->erase(filename);

        int time = game_loop(filename);
        Pmenupal->set();
        if (Ptop->objects_flipped) {
            internal_error("playlevel Ptop->objects_flipped!");
        }
        char time_message[100] = "";
        update_top_ten(time, time_message, internal_index, nullptr);

        // Check to see if we unlock a new internal level
        bool unlocked_new_level = false;
        if (time > 0) {
            pplayer->skipped[internal_index] = 0;
            if (pplayer->levels_completed == internal_index && Single) {
                pplayer->levels_completed++;
                if (pplayer->levels_completed < TotalLevelCount) {
                    unlocked_new_level = true;
                }
            }
            State->save();
        }
        int choice = menu_level(internal_index, unlocked_new_level, time_message, nullptr);
        Prec1->erase(filename);
        Prec2->erase(filename);
        if (choice == 0) {
            pplayer->selected_level = internal_index;
            if (unlocked_new_level) {
                pplayer->selected_level += 1;
            }
            return;
        }
        // if(choice == 1) {
        //     continue;
        // }
        if (choice == 2) {
            internal_index++;
            pplayer->selected_level = internal_index;
        }
        if (choice == 3) {
            // Skip level:
            if (internal_index != pplayer->levels_completed) {
                internal_error("internal_index != pplayer->levels_completed!");
            }
            pplayer->skipped[internal_index] = 1;
            internal_index++;
            pplayer->selected_level = internal_index;
            pplayer->levels_completed++;
            State->save();
        }
    }
}

// Menu to choose an internal level to play
void menu_play() {
    while (true) {
        int p1 = get_player_index(State->player1);
        player* pplayer1 = &State->players[p1];
        int levels_completed = pplayer1->levels_completed + 1;
        if (!State->single) {
            int p2 = get_player_index(State->player2);
            player* pjatekos2 = &State->players[p2];
            if (levels_completed < pjatekos2->levels_completed + 1) {
                levels_completed = pjatekos2->levels_completed + 1;
            }
        }

        if (levels_completed > TotalLevelCount) {
            levels_completed = TotalLevelCount;
        }

        navigator nav;
        nav.selected_index = pplayer1->selected_level + 1;
        nav.max_visible_entries = NAVIGATOR_DEFAULT_VISIBLE_ENTRIES;
        nav.x1 = NAVIGATOR_DEFAULT_X1;
        nav.y1 = NAVIGATOR_DEFAULT_Y1;
        nav.dy = NAVIGATOR_DEFAULT_DY;
        nav.enable_esc = true;
        strcpy(nav.title, "Select Level!");

        strcpy(NavigatorEntries[0], "External File");
        for (int i = 0; i < levels_completed; i++) {
            char tmp[NAVIGATOR_ENTRY_TEXT_LENGTH];
            itoa(i + 1, tmp, 10);
            strcat(tmp, " ");
            if (pplayer1->skipped[i]) {
                strcat(tmp, "SKIPPED!");
            } else {
                strcat(tmp, get_internal_levelname(i));
            }
            if (strlen(tmp) > NAVIGATOR_ENTRY_TEXT_LENGTH - 5) {
                internal_error("play! strlen( tmp ) > NAVIGATOR_ENTRY_TEXT_LENGTH-5!");
            }
            strcpy(NavigatorEntries[i + 1], tmp);
        }

        nav.setup(levels_completed + 1, 0);

        int choice = nav.navigate();
        if (choice < 0) {
            return;
        }
        if (choice == 0) {
            pplayer1->selected_level = -1;
            menu_external_levels();
        } else {
            playlevel(choice - 1);
        }
    }
}