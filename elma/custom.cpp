#include "custom.h"
#include "dinput.h"
#include "state.h"
#include "w_k.h"
#include "w_v.h"
#include "all.h"

// Customize (Controls Menu)

#define UNIVERSAL_KEYS_OFFSET 3
int UniversalKeyPointersLength = 6;
pkey_array UniversalKeyPointers; // Universal controls

#define PLAYER_KEYS_OFFSET 0
int KeyPointer_Length = 8;
pkey_array Player1KeyPointers; // Player controls
pkey_array Player2KeyPointers; // Player controls

// Await keypress to choose new key for one control
static void prompt_control(int length, pkey_array ppkey, int index) {
    strcpy(NavigatorEntries2[index], "_");
    navigator nav;
    nav.selected_index = index;
    nav.max_visible_entries = 10;
    nav.x1 = 60;
    nav.x2 = 400;
    nav.y1 = 86;
    nav.dy = 40;
    nav.enable_esc = true;
    strcpy(nav.title, "Customize controls");
    nav.setup(length, 1);

    // Render only
    nav.navigate(nullptr, 0, true);
    while (true) {
        mv_check();
        for (DIK_Code keycode = 1; keycode < MAX_KEYCODE; keycode++) {
            if (is_key_down(DIK_ESCAPE)) {
                return;
            }
            if (keycode == DIK_RETURN || keycode == DIK_ESCAPE) {
                continue;
            }
            if (!is_key_down(keycode)) {
                continue;
            }
            // Disallow multiple controls being mapped to same key
            for (int i = UNIVERSAL_KEYS_OFFSET; i < UniversalKeyPointersLength; i++) {
                if (*UniversalKeyPointers[i] == keycode) {
                    *UniversalKeyPointers[i] = 0;
                }
            }
            for (int i = PLAYER_KEYS_OFFSET; i < KeyPointer_Length; i++) {
                if (*Player1KeyPointers[i] == keycode) {
                    *Player1KeyPointers[i] = 0;
                }
                if (*Player2KeyPointers[i] == keycode) {
                    *Player2KeyPointers[i] = 0;
                }
            }
            *ppkey[index] = keycode;
            return;
        }
        nav.render();
    }
}

// Setup the menu to display one control key
static void load_control(pkey_array ppkey, int offset, const char* label, DIK_Code* pkey) {
    strcpy(NavigatorEntries[offset], label);
    const char* key_text = dik_to_text(*pkey);
    char tmp[20] = "";
    const char* src;
    if (!key_text) {
        if (!*pkey) {
            sprintf(tmp, "???");
        } else {
            sprintf(tmp, "Key code: %d", *pkey);
        }
        src = tmp;
    } else {
        src = key_text;
    }
    strcpy(NavigatorEntries2[offset], src);
    ppkey[offset] = pkey;
}

// Setup the menu to display the universal control options
static void load_universal_controls() {
    strcpy(NavigatorEntries[0], "Reset all controls to default");
    NavigatorEntries2[0][0] = 0;
    strcpy(NavigatorEntries[1], "Customize Player A");
    NavigatorEntries2[1][0] = 0;
    strcpy(NavigatorEntries[2], "Customize Player B");
    NavigatorEntries2[2][0] = 0;
    load_control(UniversalKeyPointers, 3, "Inc. Screen Size", &State->key_increase_screen_size);
    load_control(UniversalKeyPointers, 4, "Dec. Screen Size", &State->key_decrease_screen_size);
    load_control(UniversalKeyPointers, 5, "Make a Screenshot", &State->key_snapshot);
}

// Setup the menu to display the control options for one player
static void load_player_controls(pkey_array ppkey, player_keys* player_key_list) {
    load_control(ppkey, 0, "Throttle", &player_key_list->gas);
    load_control(ppkey, 1, "Brake", &player_key_list->brake);
    load_control(ppkey, 2, "Rotate left", &player_key_list->left_volt);
    load_control(ppkey, 3, "Rotate right", &player_key_list->right_volt);
    load_control(ppkey, 4, "Change direction", &player_key_list->turn);
    load_control(ppkey, 5, "Toggle Navigator", &player_key_list->toggle_minimap);
    load_control(ppkey, 6, "Toggle Time", &player_key_list->toggle_time);
    load_control(ppkey, 7, "Toggle Show/Hide", &player_key_list->toggle_visibility);
}

// Customize Controls
void menu_customize() {
    // Initialize Player1KeyPointers and Player2KeyPointers so we can check all the keys in prompt_control
    load_player_controls(Player1KeyPointers, &State->keys1);
    load_player_controls(Player2KeyPointers, &State->keys2);

    int choice = 0;
    while (true) {
        navigator nav;
        nav.max_visible_entries = 10;
        nav.x1 = 60;
        nav.x2 = 400;
        nav.y1 = 86;
        nav.dy = 40;
        nav.enable_esc = true;
        nav.selected_index = choice;
        strcpy(nav.title, "Customize controls");
        load_universal_controls();
        nav.setup(UniversalKeyPointersLength, 1);
        choice = nav.navigate();
        if (choice < 0) {
            return;
        }
        if (choice == 0) {
            // Reset all controls to default
            State->resetcontrols();
            load_player_controls(Player1KeyPointers, &State->keys1);
            load_player_controls(Player2KeyPointers, &State->keys2);
            load_universal_controls();
        }
        if (choice == 1) {
            // Customize Player A
            menu_customize_player(Player1KeyPointers, &State->keys1, "A");
        } else if (choice == 2) {
            // Customize Player B
            menu_customize_player(Player2KeyPointers, &State->keys2, "B");
        } else if (choice >= 3 && choice < UniversalKeyPointersLength) {
            // Modify universal control
            prompt_control(UniversalKeyPointersLength, UniversalKeyPointers, choice);
        }
    }
}

// Menu for change controls for one player
void menu_customize_player(pkey_array ppkey, player_keys* player_key_list, const char* label_A_or_B) {
    int choice = 0;
    while (true) {
        navigator nav;
        nav.max_visible_entries = 10;
        nav.x1 = 60;
        nav.x2 = 400;
        nav.y1 = 86;
        nav.dy = 40;
        nav.enable_esc = true;
        nav.selected_index = choice;
        strcpy(nav.title, "Customize Player ");
        strcat(nav.title, label_A_or_B);
        load_player_controls(ppkey, player_key_list);
        nav.setup(KeyPointer_Length, 1);
        choice = nav.navigate();
        if (choice < 0) {
            return;
        }
        if (choice < KeyPointer_Length) {
            prompt_control(KeyPointer_Length, ppkey, choice);
        }
    }
}