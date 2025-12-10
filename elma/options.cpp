#include "options.h"
#include "custom.h"
#include "jaketos.h"
#include "load.h"
#include "menukep.h"
#include "state.h"
#include "valaszt2.h"
#include "w_k.h"
#include "all.h"

bool SoundInitialized = false;

void menu_help() {
    menu men;
    men.add_line_centered("Default controls:", SCREEN_WIDTH / 2, 20);
    men.add_line("UP", SCREEN_WIDTH / 2 - 230, 80 + 0 * 32);
    men.add_line("- Accelerate", SCREEN_WIDTH / 2 - 100, 80 + 0 * 32);
    men.add_line("DOWN", SCREEN_WIDTH / 2 - 230, 80 + 1 * 32);
    men.add_line("- Block Wheels", SCREEN_WIDTH / 2 - 100, 80 + 1 * 32);
    men.add_line("LEFT", SCREEN_WIDTH / 2 - 230, 80 + 2 * 32);
    men.add_line("- Rotate AntiClockwise", SCREEN_WIDTH / 2 - 100, 80 + 2 * 32);
    men.add_line("RIGHT", SCREEN_WIDTH / 2 - 230, 80 + 3 * 32);
    men.add_line("- Rotate Clockwise", SCREEN_WIDTH / 2 - 100, 80 + 3 * 32);
    men.add_line("SPACE", SCREEN_WIDTH / 2 - 230, 80 + 4 * 32);
    men.add_line("- Turn Around", SCREEN_WIDTH / 2 - 100, 80 + 4 * 32);
    men.add_line("V", SCREEN_WIDTH / 2 - 230, 80 + 5 * 32);
    men.add_line("- View Box Toggle", SCREEN_WIDTH / 2 - 100, 80 + 5 * 32);
    men.add_line("T", SCREEN_WIDTH / 2 - 230, 80 + 6 * 32);
    men.add_line("- Time Display Toggle", SCREEN_WIDTH / 2 - 100, 80 + 6 * 32);
    men.add_line_centered("After you have eaten all the fruits,", SCREEN_WIDTH / 2, 80 + 9 * 32);
    men.add_line_centered("touch the flower!", SCREEN_WIDTH / 2, 80 + 10 * 32);
    empty_keypress_buffer();
    while (true) {
        if (keypress_in_buffer()) {
            int c = get_keypress();
            if (c == KEY_ESC || c == KEY_ENTER) {
                return;
            }
        }
        men.render();
    }
}

void menu_options() {
    int secondarybuffer = State->secondarybuffer;
    int choice = 0;
    while (true) {
        navigator nav;
        nav.selected_index = choice;
        nav.max_visible_entries = 11;
        nav.x1 = 72;
        nav.x2 = 390;
        nav.y1 = 77;
        nav.dy = 36;
        nav.enable_esc = true;
        strcpy(nav.title, "Options");

        strcpy(NavigatorEntries[0], "Play mode:");
        int show_flag_tag_option = 0;
        if (State->single) {
            strcpy(NavigatorEntries2[0], "Single Player");
        } else {
            show_flag_tag_option = 1;
            strcpy(NavigatorEntries2[0], "Multiplayer");
            strcpy(NavigatorEntries[1], "Flag Tag:");
            if (State->flag_tag) {
                strcpy(NavigatorEntries2[1], "On");
            } else {
                strcpy(NavigatorEntries2[1], "Off");
            }
        }

        sprintf(NavigatorEntries[show_flag_tag_option + 1], "Player A:");
        sprintf(NavigatorEntries2[show_flag_tag_option + 1], State->player1);
        sprintf(NavigatorEntries[show_flag_tag_option + 2], "Player B:");
        sprintf(NavigatorEntries2[show_flag_tag_option + 2], State->player2);

        strcpy(NavigatorEntries[show_flag_tag_option + 3], "Sound:");
        if (State->soundon) {
            sprintf(NavigatorEntries2[show_flag_tag_option + 3], "Enabled");
        } else {
            sprintf(NavigatorEntries2[show_flag_tag_option + 3], "Disabled");
        }

        strcpy(NavigatorEntries[show_flag_tag_option + 4], "Sound Optimization:");
        if (State->secondarybuffer) {
            sprintf(NavigatorEntries2[show_flag_tag_option + 4], "Compatibility");
        } else {
            sprintf(NavigatorEntries2[show_flag_tag_option + 4], "Best Quality");
        }

        sprintf(NavigatorEntries[show_flag_tag_option + 5], "Animated Menus:");
        if (State->animatedmenus) {
            sprintf(NavigatorEntries2[show_flag_tag_option + 5], "Yes");
        } else {
            sprintf(NavigatorEntries2[show_flag_tag_option + 5], "No");
        }

        sprintf(NavigatorEntries[show_flag_tag_option + 6], "Video Detail:");
        if (State->highquality) {
            sprintf(NavigatorEntries2[show_flag_tag_option + 6], "High");
        } else {
            sprintf(NavigatorEntries2[show_flag_tag_option + 6], "Low");
        }

        sprintf(NavigatorEntries[show_flag_tag_option + 7], "Animated Objects:");
        if (State->animatedobjects) {
            sprintf(NavigatorEntries2[show_flag_tag_option + 7], "Yes");
        } else {
            sprintf(NavigatorEntries2[show_flag_tag_option + 7], "No");
        }

        sprintf(NavigatorEntries[show_flag_tag_option + 8], "Swap Bikes:");
        if (State->aplayerabike) {
            sprintf(NavigatorEntries2[show_flag_tag_option + 8], "No");
        } else {
            sprintf(NavigatorEntries2[show_flag_tag_option + 8], "Yes");
        }

        sprintf(NavigatorEntries[show_flag_tag_option + 9], "Customize Controls ...");
        sprintf(NavigatorEntries2[show_flag_tag_option + 9], "");

        nav.setup(show_flag_tag_option + 10, 1);

        choice = nav.navigate();
        if (choice < 0) {
            if (secondarybuffer != State->secondarybuffer && SoundInitialized) {
                menu men;
                men.add_line_centered("You modified the sound buffer", SCREEN_WIDTH / 2, 140 + 0 * 50);
                men.add_line_centered("optimization! As you already", SCREEN_WIDTH / 2, 140 + 1 * 50);
                men.add_line_centered("used the sound in this session,", SCREEN_WIDTH / 2, 140 + 2 * 50);
                men.add_line_centered("this will only take effect", SCREEN_WIDTH / 2, 140 + 3 * 50);
                men.add_line_centered("if you restart the game.", SCREEN_WIDTH / 2, 140 + 4 * 50);
                empty_keypress_buffer();
                while (true) {
                    if (keypress_in_buffer()) {
                        int c = get_keypress();
                        if (c == KEY_ESC || c == KEY_ENTER) {
                            break;
                        }
                    }
                    men.render();
                }
            }
            return;
        }
        if (choice == 0) {
            State->single = !State->single;
        }
        if (choice == 1) {
            if (show_flag_tag_option) {
                State->flag_tag = !State->flag_tag;
            }
        }
        if (show_flag_tag_option) {
            choice -= 1;
        }
        if (choice == 1) {
            menu_choose_player(true, true);
        } else if (choice == 2) {
            menu_choose_player(false, true);
        } else if (choice == 3) {
            State->soundon = !State->soundon;
        } else if (choice == 4) {
            State->secondarybuffer = !State->secondarybuffer;
        } else if (choice == 5) {
            State->animatedmenus = !State->animatedmenus;
        } else if (choice == 6) {
            State->highquality = !State->highquality;
            invalidate_ptop();
        } else if (choice == 7) {
            State->animatedobjects = !State->animatedobjects;
        } else if (choice == 8) {
            State->aplayerabike = !State->aplayerabike;
        } else if (choice == 9) {
            menu_customize();
        }
        if (show_flag_tag_option) {
            choice += 1;
        }
    }
}