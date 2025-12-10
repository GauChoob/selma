#include "dialog.h"
#include "abc8.h"
#include "d_pic.h"
#include "edituj.h"
#include "menukep.h"
#include "pic8.h"
#include "w_k.h"
#include "w_v.h"
#include "all.h"

// Internal Editor Dialog Box

bool InEditor = false;
const unsigned char DialogPaletteId = 4;
const unsigned char DialogBorderPaletteId = 0;
const unsigned char ButtonPaletteId = 8;

// Draw a box with a border and fill
void render_box(pic8* ppic, int x1, int y1, int x2, int y2, unsigned char fill_id, unsigned char border_id) {
    ppic->fill_box(x1, y1, x2, y2, fill_id);
    ppic->line(x1, y1, x2, y1, border_id);
    ppic->line(x1, y2, x2, y2, border_id);
    ppic->line(x1, y1, x1, y2, border_id);
    ppic->line(x2, y1, x2, y2, border_id);
}

// Draw a box with a border and fill
void render_box(pic8* ppic, box boxa, unsigned char fill_id, unsigned char border_id) {
    render_box(ppic, boxa.x1, boxa.y1, boxa.x2, boxa.y2, fill_id, border_id);
}

// Return 1 if the coordinates are within the specified box
bool is_in_box(int x, int y, box boxa) {
    if (x >= boxa.x1 && x <= boxa.x2 && y >= boxa.y1 && y <= boxa.y2) {
        return true;
    } else {
        return false;
    }
}

// Show a dialog (editor-style).
// DIALOG_BUTTONS is a special code for the next entries to be buttons
// DIALOG_RETURN is a special code in the first button to immediately return and not wait for input
// e.g. dialog("Hello World", DIALOG_BUTTONS, "Yes", "No");
// You can press the first letter of any button to choose it as well as use the mouse
// Returns the index of the selected button
int dialog(const char* text1, const char* text2, const char* text3, const char* text4, const char* text5,
           const char* text6, const char* text7, const char* text8, const char* text9, const char* text10,
           const char* text11, const char* text12, const char* text13, const char* text14, const char* text15,
           const char* text16, const char* text17, const char* text18, const char* text19, const char* text20,
           const char* text21, const char* text22, const char* text23, const char* text24) {
    // Initialize Text
    const char* text_array[30] = {text1,  text2,  text3,  text4,  text5,  text6,  text7,  text8,
                                  text9,  text10, text11, text12, text13, text14, text15, text16,
                                  text17, text18, text19, text20, text21, text22, text23, text24};
    int text_length = 24;
    for (int i = 0; i < 24; i++) {
        if (!text_array[i]) {
            text_length = i;
            break;
        }
    }
    // Initialize Buttons
    const char* button_array[30];
    for (int i = 0; i < 24; i++) {
        button_array[i] = nullptr;
    }
    int button_length = 0;
    for (int i = 0; i < text_length; i++) {
        if (strcmp(text_array[i], DIALOG_BUTTONS) == 0) {
            button_length = text_length - i - 1;
            if (button_length <= 0) {
                internal_error("dialog button_length <= 0!");
            }
            text_length = i;
            for (int j = 0; j < button_length; j++) {
                button_array[j] = text_array[text_length + j + 1];
            }
            break;
        }
    }
    if (button_length == 0) {
        // Default case if no buttons are provided
        button_length = 1;
        button_array[0] = "OK";
    }

    // No buttons option
    int immediately_return = 0;
    if (button_length == 1 && strcmpi(button_array[0], DIALOG_RETURN) == 0) {
        button_length = 0;
        immediately_return = 1;
    }

    if (text_length < 1) {
        internal_error("dialog text_length < 1");
    }

    // If we are in the editor, keep the current mouse position, or else center the mouse
    if (InEditor) {
        erase_mouse();
    } else {
        // TODO we probably want to delete this after migrating to SDL
        MouseX = SCREEN_WIDTH / 2;
        MouseY = SCREEN_HEIGHT / 2;
    }
    invalidate_editor_gui_and_canvas();

    // Determine max width of the dialog box, then draw it
    int xsize = 0;
    for (int i = 0; i < text_length; i++) {
        if (xsize < Pabc2->len(text_array[i]) + 16) {
            xsize = Pabc2->len(text_array[i]) + 16;
        }
    }
    int dy = 20;
    int ysize = text_length * dy + 50;
    int x1 = SCREEN_WIDTH / 2 - xsize / 2;
    int y1 = SCREEN_HEIGHT / 2 - ysize / 2;
    int x2 = SCREEN_WIDTH / 2 + xsize / 2;
    int y2 = SCREEN_HEIGHT / 2 + ysize / 2;
    render_box(BufferMain, x1, y1, x2, y2, DialogPaletteId, DialogBorderPaletteId);

    // Draw text
    for (int i = 0; i < text_length; i++) {
        Pabc2->write_centered(BufferMain, SCREEN_WIDTH / 2, y1 + 22 + i * dy, text_array[i]);
    }

    // Draw buttons
    int button_array_x1[15], button_array_x2[15], button_y1 = y2 - 30, button_y2 = y2 - 10;
    int button_dx = 80;
    if (button_length == 1) {
        button_array_x1[0] = SCREEN_WIDTH / 2;
    }
    if (button_length == 2) {
        button_array_x1[0] = SCREEN_WIDTH / 2 - button_dx / 2;
        button_array_x1[1] = SCREEN_WIDTH / 2 + button_dx / 2;
    }
    if (button_length == 3) {
        button_array_x1[0] = SCREEN_WIDTH / 2 - button_dx;
        button_array_x1[1] = SCREEN_WIDTH / 2;
        button_array_x1[2] = SCREEN_WIDTH / 2 + button_dx;
    }
    if (button_length > 3) {
        internal_error("dialog button_length > 3");
    }
    for (int i = 0; i < button_length; i++) {
        int xs = (Pabc2->len(button_array[i]) + 10);
        button_array_x2[i] = button_array_x1[i] + xs / 2;
        button_array_x1[i] = button_array_x1[i] - xs / 2;
        render_box(BufferMain, button_array_x1[i], button_y1, button_array_x2[i], button_y2, ButtonPaletteId,
                   DialogBorderPaletteId);
        Pabc2->write_centered(BufferMain, (button_array_x2[i] + button_array_x1[i]) / 2, button_y1 + 14,
                              button_array[i]);
    } // OBJDIFF: minor equivalent change without affecting alignment

    // Display dialog
    blit_front(BufferMain);
    draw_mouse();

    // Immediately exist if DIALOG_RETURN
    if (immediately_return) {
        if (!InEditor) {
            erase_mouse();
        }
        return 0;
    }

    // Await input
    get_left_mouse_click();
    get_right_mouse_click();
    while (true) {
        // Check if we press the first letter of each button, and return the index
        while (keypress_in_buffer()) {
            int c = get_keypress();
            if (button_length == 1) {
                // ESC/ENTER only if 1 button exists
                if (c == KEY_ESC || c == KEY_ENTER) {
                    if (!InEditor) {
                        erase_mouse();
                    }
                    return 0;
                }
            }
            for (int i = 0; i < button_length; i++) {
                if (c == tolower(*(button_array[i]))) {
                    if (!InEditor) {
                        erase_mouse();
                    }
                    return i;
                }
            }
        }

        // Right mouse click: exit if only 1 button
        if (get_right_mouse_click()) {
            if (button_length == 1) {
                if (!InEditor) {
                    erase_mouse();
                }
                return 0;
            }
        }

        // Left click: check for button clicks and return index
        if (get_left_mouse_click()) {
            int new_x = 0, new_y = 0;
            get_mouse_position(&new_x, &new_y);
            erase_mouse();
            MouseX = new_x;
            MouseY = new_y;
            draw_mouse();
            // Most nezzuk meg, hogy hova kattintott:
            for (int i = 0; i < button_length; i++) {
                if (new_x >= button_array_x1[i] && new_x <= button_array_x2[i] && new_y >= button_y1 &&
                    new_y <= button_y2) {
                    if (!InEditor) {
                        erase_mouse();
                    }
                    return i;
                }
            }
            continue;
        }

        // Update mouse position
        int new_x = 0, new_y = 0;
        get_mouse_position(&new_x, &new_y);
        if (new_x == MouseX && new_y == MouseY) {
            continue;
        }
        erase_mouse();
        MouseX = new_x;
        MouseY = new_y;
        draw_mouse();
    }
}
