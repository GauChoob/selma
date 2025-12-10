#include "pextmenu.h"
#include "kozos.h"
#include "lejatszo.h"
#include "load.h"
#include "mainmenu.h"
#include "menukep.h"
#include "play.h"
#include "recorder.h"
#include "state.h"
#include "valaszt2.h"
#include "w_dd.h"
#include "w_v.h"
#include "all.h"

// "Play External Menu"

// Sort
static void sort_external_levels(int count) {
    // TODO - inefficient bubble sort
    for (int i = 0; i < count + 3; i++) {
        for (int j = 0; j < count - 1; j++) {
            char* filename1 = NavigatorEntries[j];
            char* filename2 = NavigatorEntries[j + 1];
            if (strcmpi_custom(filename2, filename1)) {
                char tmp[20];
                strcpy(tmp, filename1);
                strcpy(filename1, filename2);
                strcpy(filename2, tmp);
            }
        }
    }
}

// Play External Menu
void menu_external_levels() {
    char filename[20];
    bool done = find_first("lev\\*.lev", filename);
    int count = 0;
    while (!done) {
        strcpy(NavigatorEntries[count], filename);
        done = find_next(filename);
        count++;
        if (count >= NavigatorEntriesMax - 4) {
            done = true;
        }
    }
    find_close();

    if (count <= 0) {
        return;
    }
    sort_external_levels(count);

    int previous_selection = 0;
    for (int i = 0; i < count; i++) {
        if (strcmpi(NavigatorEntries[i], State->external_filename) == 0) {
            previous_selection = i;
        }
    }

    navigator nav;
    nav.selected_index = previous_selection;
    nav.max_visible_entries = NAVIGATOR_DEFAULT_VISIBLE_ENTRIES;
    nav.x1 = NAVIGATOR_DEFAULT_X1;
    nav.y1 = NAVIGATOR_DEFAULT_Y1;
    nav.dy = NAVIGATOR_DEFAULT_DY;
    nav.enable_esc = true;
    strcpy(nav.title, "Select External File!");

    nav.setup(count, 0);

    while (true) {
        int choice = nav.navigate();
        if (choice < 0) {
            return;
        }
        char filename[20];
        if (strlen(nav.entries[choice]) > 15) {
            internal_error("menu_external_levels choice too long!");
        }
        strcpy(filename, nav.entries[choice]);
        strcpy(State->external_filename, filename);

        while (true) {
            loading_screen();
            if (!load_level_play(filename)) {
                break;
            }
            Prec1->erase(filename);
            Prec2->erase(filename);
            int time = game_loop(filename);
            Pmenupal->set();
            char time_message[100] = "";
            update_top_ten(time, time_message, 0, filename);
            int choice = menu_level(0, false, time_message, filename);
            if (choice == 0) {
                Prec1->erase(filename);
                Prec2->erase(filename);
                break;
            }
        }
    }
}