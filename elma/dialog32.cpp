#include "dialog32.h"
#include "menukep.h"
#include "w_k.h"
#include "all.h"

// Menu Dialog Box

// Display the menu with the provided text, then return the key pressed by the user.
// If text1 == MENU_DIALOG_ONLY_ESC ("ESC"), then KEY_ESC will be the only accepted key to quit this menu (unused
// feature)
int menu_dialog(const char* text1, const char* text2, const char* text3, const char* text4, const char* text5,
                const char* text6) {
    // Initialize and count number of entries
    const char* text_array[6 + 1];
    text_array[0] = text1;
    text_array[1] = text2;
    text_array[2] = text3;
    text_array[3] = text4;
    text_array[4] = text5;
    text_array[5] = text6;
    text_array[6] = nullptr;
    int text_count = 0;
    while (text_array[text_count] && text_count < 6) {
        text_count += 1;
    }

    // Check for "ESC" as first string to only allow that button
    bool esc_only = false;
    if (strcmp(text1, MENU_DIALOG_ONLY_ESC) == 0) {
        esc_only = true;
        for (int i = 0; i < text_count; i++) {
            text_array[i] = text_array[i + 1];
        }
        text_count -= 1;
    }

    // Build the menu
    menu men;
    int dy = 40;
    int y0 = SCREEN_HEIGHT / 2 - (text_count - 1) / 2 * dy;
    for (int i = 0; i < text_count; i++) {
        men.add_line_centered(text_array[i], SCREEN_WIDTH / 2, y0 + i * dy);
    }

    // Render and prompt for any key
    empty_keypress_buffer();
    while (true) {
        if (keypress_in_buffer()) {
            int c = get_keypress();
            if (esc_only) {
                if (c == KEY_ESC) {
                    return c;
                }
            } else {
                return c;
            }
        }
        men.render();
    }
}