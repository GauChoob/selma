#include "edittolt.h"
#include "abc8.h"
#include "d_pic.h"
#include "dialog.h"
#include "display.h"
#include "edituj.h"
#include "gyuru.h"
#include "kozos.h"
#include "lgrfile.h"
#include "load.h"
#include "mainmenu.h"
#include "menukep.h"
#include "pic8.h"
#include "state.h"
#include "topol.h"
#include "w_k.h"
#include "w_v.h"
#include "all.h"

// Internal editor pop-up dialogs

static const unsigned char LevelNameDialogPaletteId = 4, LevelNameDialogBorderPaletteId = 5;
static const unsigned char EditorListPaletteId = 6, EditorListSelectedPaletteId = 7;

static const int EditorListMaxLength = 1000; // Max number of files in list to display
#define EDITOR_LIST_MAX_LENGTH_STRING "1000"
static char* EditorListBuffer = nullptr;

bool DisplayPolygons = true;
bool DisplayGrassPolygons = true;
bool DisplayObjects = true;

// Sort a list alphabetically
static void sort_external_levels(int list_length) {
    for (int i = 0; i < list_length + 3; i++) {
        for (int j = 0; j < list_length - 1; j++) {
            char* name1 = &EditorListBuffer[j * 10];
            char* name2 = &EditorListBuffer[(j + 1) * 10];
            if (strcmpi_custom(name2, name1)) {
                char tmp[20];
                strcpy(tmp, name1);
                strcpy(name1, name2);
                strcpy(name2, tmp);
            }
        }
    }
}

// Load a level for the editor
static void open_level(const char* filename) {
    if (!Ptop) {
        internal_error("open_level !Ptop");
    }
    if (!*filename) {
        internal_error("open_level !*filename");
    }
    char tmp[15];
    if (strlen(filename) > 8) {
        internal_error("open_level strlen(filename) > 8");
    }
    strcpy(tmp, filename);
    strcat(tmp, ".lev");

    if (strlen(tmp) > 12) {
        internal_error("open_level strlen( tmp ) > 12!");
    }
    strcpy(State->editor_filename, tmp);
    LevelChanged = false;
    if (!load_level_editor(tmp, true)) {
        State->editor_filename[0] = 0;
    }

    zoom_fill();
}

// Update the selection box when selecting a level/lgr/etc
static void adjust_selection_box(int* plist_selection, int* plist_viewpoint, int list_length, int list_box_height) {
    // Make sure we are selecting an item that is within range
    if (*plist_selection < 0) {
        *plist_selection = 0;
    }
    if (*plist_selection > list_length - 1) {
        *plist_selection = list_length - 1;
    }
    // Scroll the selection view up/down to always display the currently selected item
    if (*plist_viewpoint > *plist_selection) {
        *plist_viewpoint = *plist_selection;
    }
    if (*plist_viewpoint < *plist_selection - list_box_height + 1) {
        *plist_viewpoint = *plist_selection - list_box_height + 1;
    }
}

// Draw an up or down arrow
static void draw_arrow(pic8* ppic, box abox, unsigned char palette_id, bool up_arrow) {
    int x1 = abox.x1;
    int y1 = abox.y1;
    int x2 = abox.x2;
    int y2 = abox.y2;
    int half_width = 16;
    x1 += half_width;
    x2 -= half_width;
    y1 += 5;
    y2 -= 8;
    int x_center = (x1 + x2) / 2;
    for (int x_one_side = x1; x_one_side <= x_center; x_one_side++) {
        int x = x_one_side;
        int y = (int)(y1 + (y2 - y1) / double(x_center - x1) * (x - x1));
        if (up_arrow) {
            y = abox.y2 - (y - abox.y1);
            ppic->ppixel(x, y, palette_id);
            ppic->ppixel(x, y - 3, palette_id);
            x = x_center + (x_center - x);
            ppic->ppixel(x, y, palette_id);
            ppic->ppixel(x, y - 3, palette_id);
        } else {
            ppic->ppixel(x, y, palette_id);
            ppic->ppixel(x, y + 3, palette_id);
            x = x_center + (x_center - x);
            ppic->ppixel(x, y, palette_id);
            ppic->ppixel(x, y + 3, palette_id);
        }
    }
}

// "Open"
void editor_window_open() {
    invalidate_editor_gui_and_canvas();
    if (LevelChanged) {
        if (dialog("There are unsaved changes in the level file.",
                   "If you open another file, you will loose these changes.", "Do you still want to continue?",
                   DIALOG_BUTTONS, "Yes", "No") == 1) {
            return;
        }
    }

    // Generate the list of levels
    if (!EditorListBuffer) {
        EditorListBuffer = new char[EditorListMaxLength * 10 + 100];
        if (!EditorListBuffer) {
            internal_error("EditorListBuffer out of memory!");
        }
    }
    for (int i = 0; i < EditorListMaxLength * 10 + 10; i++) {
        EditorListBuffer[i] = 0;
    }
    char filename[20];
    bool done = find_first("lev\\*.lev", filename);
    int list_length = 0;
    while (!done) {
        if (strlen(filename) > 14) {
            internal_error("editor_window_open strlen(filename) > 14");
        }
        char* plist = &EditorListBuffer[list_length * 10];
        strcpy(plist, filename);
        int i = 0;
        while (plist[i] != '.') {
            if (!plist[i]) {
                internal_error("editor_window_open level missing dot: ", plist);
            }
            i++;
        }
        plist[i] = 0;
        if (strlen(plist) > 8) {
            internal_error("editor_window_open strlen(plist) > 8");
        }

        done = find_next(filename);
        list_length++;
        if (list_length >= EditorListMaxLength) {
            dialog("Number of files > " EDITOR_LIST_MAX_LENGTH_STRING " in open dialog box!",
                   "Could not load all the files!");
            done = true;
        }
    }
    find_close();
    if (list_length < 1) {
        dialog("There are no level files (*.lev) in the LEV directory!");
        return;
    }

    sort_external_levels(list_length);

    int list_selection = 0;
    for (int i = 0; i < list_length; i++) {
        char tmp[50];
        strcpy(tmp, &EditorListBuffer[i * 10]);
        strcat(tmp, ".lev");
        if (strcmpi(tmp, State->editor_filename) == 0) {
            list_selection = i;
        }
    }

    // Draw and await input
    int list_box_height = 10;
    int dy = 20;
    int x1 = 200;
    int y1 = 100;
    int x2 = 401;
    int y2 = 174 + list_box_height * dy;
    int lx1 = x1 + 10;
    int ly1 = y1 + 37;
    int lx2 = lx1 + 100;
    int ly2 = ly1 + list_box_height * dy;

    box box_up = {x1 + 10, y1 + 11, x1 + 110, y1 + 31};
    box box_down = {x1 + 10, y2 - 30, x1 + 110, y2 - 10};
    box box_cancel = {x1 + 121, (y2 + y1) / 2 - 10, x1 + 121 + 70, (y2 + y1) / 2 + 10};

    int list_viewpoint = 0;
    int list_prev_viewpoint = -1;
    int list_prev_selection = 0;
    empty_keypress_buffer();
    get_left_mouse_click();
    while (true) {
        while (keypress_in_buffer()) {
            int c = get_keypress();
            if (c == KEY_ESC) {
                return;
            }
            if (c == KEY_ENTER) {
                adjust_selection_box(&list_selection, &list_viewpoint, list_length, list_box_height);
                open_level(&EditorListBuffer[list_selection * 10]);
                return;
            }
            if (c == KEY_UP) {
                list_selection--;
            }
            if (c == KEY_PGUP) {
                list_selection -= list_box_height - 1;
            }
            if (c == KEY_DOWN) {
                list_selection++;
            }
            if (c == KEY_PGDOWN) {
                list_selection += list_box_height - 1;
            }
        }
        if (get_left_mouse_click()) {
            int mouse_x = 0, mouse_y = 0;
            get_mouse_position(&mouse_x, &mouse_y);
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
            if (is_in_box(mouse_x, mouse_y, box_down)) {
                list_selection += list_box_height - 1;
            }
            if (is_in_box(mouse_x, mouse_y, box_up)) {
                list_selection -= list_box_height - 1;
            }
            if (is_in_box(mouse_x, mouse_y, box_cancel)) {
                return;
            }
            if (mouse_x > lx1 && mouse_x < lx2 && mouse_y > ly1 && mouse_y < ly2) {
                if (mouse_y < ly1 + dy * list_box_height) {
                    int index = (mouse_y - ly1) / dy;
                    index += list_viewpoint;
                    if (index < list_length) {
                        open_level(&EditorListBuffer[index * 10]);
                        return;
                    }
                }
            }
        }
        adjust_selection_box(&list_selection, &list_viewpoint, list_length, list_box_height);
        if (list_viewpoint != list_prev_viewpoint || list_selection != list_prev_selection) {
            erase_mouse();
            render_box(BufferMain, x1, y1, x2, y2, DialogPaletteId, DialogBorderPaletteId);
            render_box(BufferMain, lx1, ly1, lx2, ly2, EditorListPaletteId, DialogBorderPaletteId);
            for (int i = 0; i < list_box_height && i < list_length; i++) {
                if (i + list_viewpoint == list_selection) {
                    BufferMain->fill_box(lx1 + 1, ly1 + i * dy + 1, lx2 - 1, ly1 + (i + 1) * dy - 1,
                                         EditorListSelectedPaletteId);
                }
                Pabc2->write(BufferMain, lx1 + 3, ly1 + 15 + i * dy, &EditorListBuffer[(i + list_viewpoint) * 10]);
            }
            render_box(BufferMain, box_up, ButtonPaletteId, DialogBorderPaletteId);
            draw_arrow(BufferMain, box_up, DialogBorderPaletteId, true);
            render_box(BufferMain, box_down, ButtonPaletteId, DialogBorderPaletteId);
            draw_arrow(BufferMain, box_down, DialogBorderPaletteId, false);
            render_box(BufferMain, box_cancel, ButtonPaletteId, DialogBorderPaletteId);
            Pabc2->write_centered(BufferMain, (box_cancel.x1 + box_cancel.x2) / 2, box_cancel.y1 + 15, "CANCEL");

            blit_front(BufferMain, x1, y1, x2, y2);
            draw_mouse();

            list_prev_viewpoint = list_viewpoint;
            list_prev_selection = list_selection;
        }
        int mouse_x = 0, mouse_y = 0;
        get_mouse_position(&mouse_x, &mouse_y);
        if (mouse_x != MouseX && mouse_y != MouseY) {
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
        }
    }
}

// Editor welcome dialog box. Almost identical to "Open"
// Differences: There's also a "New" button but it's identical to the "Cancel" button at the moment
void editor_window_welcome() {
    invalidate_editor_gui_and_canvas();
    // Difference: don't check LevelChanged

    // Generate the list of levels
    if (!EditorListBuffer) {
        EditorListBuffer = new char[EditorListMaxLength * 10 + 100];
        if (!EditorListBuffer) {
            internal_error("EditorListBuffer out of memory!");
        }
    }
    for (int i = 0; i < EditorListMaxLength * 10 + 10; i++) {
        EditorListBuffer[i] = 0;
    }
    char filename[20];
    bool done = find_first("lev\\*.lev", filename);
    int list_length = 0;
    while (!done) {
        if (strlen(filename) > 14) {
            internal_error("editor_window_welcome strlen(filename) > 14");
        }
        char* plist = &EditorListBuffer[list_length * 10];
        strcpy(plist, filename);

        int i = 0;
        while (plist[i] != '.') {
            if (!plist[i]) {
                internal_error("editor_window_welcome level missing dot: ", plist);
            }
            i++;
        }
        plist[i] = 0;
        if (strlen(plist) > 8) {
            internal_error("editor_window_welcome strlen(plist) > 8");
        }

        done = find_next(filename);
        list_length++;
        if (list_length >= EditorListMaxLength) {
            dialog("Number of files > " EDITOR_LIST_MAX_LENGTH_STRING " in open dialog box!",
                   "Could not load all the files!");
            done = true;
        }
    }
    find_close();
    if (list_length < 1) {
        // Difference: no dialog
        State->editor_filename[0] = 0;
        return;
    }
    sort_external_levels(list_length);
    int list_selection = 0;
    for (int i = 0; i < list_length; i++) {
        char tmp[50];
        strcpy(tmp, &EditorListBuffer[i * 10]);
        strcat(tmp, ".lev");
        if (strcmpi(tmp, State->editor_filename) == 0) {
            list_selection = i;
        }
    }

    // Difference: this is missing in Open
    State->editor_filename[0] = 0; // TODO we also change this below, do we really want to keep this line?

    // Draw and await input
    int list_box_height = 10;
    int dy = 20;
    int x1 = 200;
    int y1 = 100;
    int x2 = 401;
    int y2 = 174 + list_box_height * dy;
    int lx1 = x1 + 10;
    int ly1 = y1 + 37;
    int lx2 = lx1 + 100;
    int ly2 = ly1 + list_box_height * dy;

    box box_up = {x1 + 10, y1 + 11, x1 + 110, y1 + 31};
    box box_down = {x1 + 10, y2 - 30, x1 + 110, y2 - 10};
    box box_cancel = {x1 + 121, (y2 + y1) / 2 - 10, x1 + 121 + 70, (y2 + y1) / 2 + 10};
    // Difference: box new
    box box_new = {x1 + 121, (y2 + y1) / 2 - 40, x1 + 121 + 70, (y2 + y1) / 2 - 20};

    int list_viewpoint = 0;
    int list_prev_viewpoint = -1;
    int list_prev_selection = 0;
    empty_keypress_buffer();
    get_left_mouse_click();
    while (true) {
        while (keypress_in_buffer()) {
            int c = get_keypress();
            if (c == KEY_ESC) {
                return;
            }
            if (c == KEY_ENTER) {
                adjust_selection_box(&list_selection, &list_viewpoint, list_length, list_box_height);
                // Difference we just save the level name instead of actually opening
                char* filename = &EditorListBuffer[list_selection * 10];
                if (strlen(filename) > 8) {
                    internal_error("editor_window_welcome strlen(filename) > 8 (1)");
                }
                strcpy(State->editor_filename, filename);
                strcat(State->editor_filename, ".lev");
                return;
            }
            if (c == KEY_UP) {
                list_selection--;
            }
            if (c == KEY_PGUP) {
                list_selection -= list_box_height - 1;
            }
            if (c == KEY_DOWN) {
                list_selection++;
            }
            if (c == KEY_PGDOWN) {
                list_selection += list_box_height - 1;
            }
        }
        if (get_left_mouse_click()) {
            int mouse_x = 0, mouse_y = 0;
            get_mouse_position(&mouse_x, &mouse_y);
            MouseX = mouse_x;
            MouseY = mouse_y;
            if (is_in_box(mouse_x, mouse_y, box_down)) {
                list_selection += list_box_height - 1;
            }
            if (is_in_box(mouse_x, mouse_y, box_up)) {
                list_selection -= list_box_height - 1;
            }
            if (is_in_box(mouse_x, mouse_y, box_cancel)) {
                return;
            }
            // Difference: New box
            if (is_in_box(mouse_x, mouse_y, box_new)) {
                State->editor_filename[0] = 0;
                return;
            }
            if (mouse_x > lx1 && mouse_x < lx2 && mouse_y > ly1 && mouse_y < ly2) {
                if (mouse_y < ly1 + dy * list_box_height) {
                    int index = (mouse_y - ly1) / dy;
                    index += list_viewpoint;
                    if (index < list_length) {
                        // Difference we just save the level name instead of actually opening
                        char* filename = &EditorListBuffer[index * 10];
                        if (strlen(filename) > 8) {
                            internal_error("editor_window_welcome strlen(filename) > 8 (2)");
                        }
                        strcpy(State->editor_filename, filename);
                        strcat(State->editor_filename, ".lev");
                        return;
                    }
                }
            }
        }
        adjust_selection_box(&list_selection, &list_viewpoint, list_length, list_box_height);
        if (list_viewpoint != list_prev_viewpoint || list_selection != list_prev_selection) {
            erase_mouse();
            render_box(BufferMain, x1, y1, x2, y2, DialogPaletteId, DialogBorderPaletteId);
            render_box(BufferMain, lx1, ly1, lx2, ly2, EditorListPaletteId, DialogBorderPaletteId);
            for (int i = 0; i < list_box_height && i < list_length; i++) {
                if (i + list_viewpoint == list_selection) {
                    BufferMain->fill_box(lx1 + 1, ly1 + i * dy + 1, lx2 - 1, ly1 + (i + 1) * dy - 1,
                                         EditorListSelectedPaletteId);
                }
                Pabc2->write(BufferMain, lx1 + 3, ly1 + 15 + i * dy, &EditorListBuffer[(i + list_viewpoint) * 10]);
            }
            render_box(BufferMain, box_up, ButtonPaletteId, DialogBorderPaletteId);
            draw_arrow(BufferMain, box_up, DialogBorderPaletteId, true);
            render_box(BufferMain, box_down, ButtonPaletteId, DialogBorderPaletteId);
            draw_arrow(BufferMain, box_down, DialogBorderPaletteId, false);
            render_box(BufferMain, box_cancel, ButtonPaletteId, DialogBorderPaletteId);
            Pabc2->write_centered(BufferMain, (box_cancel.x1 + box_cancel.x2) / 2, box_cancel.y1 + 15, "CANCEL");
            render_box(BufferMain, box_new, ButtonPaletteId, DialogBorderPaletteId);
            Pabc2->write_centered(BufferMain, (box_new.x1 + box_new.x2) / 2, box_new.y1 + 15, "NEW");

            blit_front(BufferMain, x1, y1, x2, y2);
            draw_mouse();

            list_prev_viewpoint = list_viewpoint;
            list_prev_selection = list_selection;
        }
        int mouse_x = 0, mouse_y = 0;
        get_mouse_position(&mouse_x, &mouse_y);
        if (mouse_x != MouseX && mouse_y != MouseY) {
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
        }
    }
}

void editor_new() {
    invalidate_editor_gui_and_canvas();
    if (LevelChanged) {
        if (dialog("There are unsaved changes in the level file.", "Do you still want to continue?", DIALOG_BUTTONS,
                   "Yes", "No") == 1) {
            return;
        }
    }
    LevelChanged = false;
    load_level_editor(DEFAULT_LEVEL_NAME, false);
    State->editor_filename[0] = 0;
    zoom_fill();
}

// TODO: we might want to completely deprecate saving locked levels since it's useless. Luckily the lock code is already
// encapsulated in a condition
bool editor_save(bool locked_option) {
    invalidate_editor_gui_and_canvas();
    if (State->editor_filename[0] == 0) {
        return editor_window_save_as(locked_option);
    }
    Ptop->save(State->editor_filename);
    LevelChanged = false;
    return true;
}

// TODO: we might want to completely deprecate saving locked levels since it's useless. Luckily the lock code is already
// encapsulated in a condition
bool editor_window_save_as(bool locked_option) {
    invalidate_editor_gui_and_canvas();
    box box_window = {20, 200, 600, 380};
    if (!locked_option) {
        box_window.y2 = 300;
    }
    box box_save = {320 - 30, 273, 320 + 30, 290};
    box box_save_locked = {320 - 45, 340, 320 + 45, 357};

    erase_mouse();
    render_box(BufferMain, box_window, DialogPaletteId, DialogBorderPaletteId);
    render_box(BufferMain, box_save, ButtonPaletteId, DialogBorderPaletteId);
    if (locked_option) {
        render_box(BufferMain, box_save_locked, ButtonPaletteId, DialogBorderPaletteId);
    }
    Pabc2->write_centered(BufferMain, (box_window.x2 + box_window.x1) / 2, 220,
                          "Type in the file name and press ENTER or click on SAVE, or press ESC to cancel!");
    if (locked_option) {
        Pabc2->write_centered(BufferMain, (box_window.x2 + box_window.x1) / 2, 320,
                              "If you click on the SAVE LOCKED button, the saved file won't be modifiable anymore. ");
    }
    Pabc2->write_centered(BufferMain, (box_save.x2 + box_save.x1) / 2, box_save.y1 + 13, "SAVE");
    if (locked_option) {
        Pabc2->write_centered(BufferMain, (box_save_locked.x2 + box_save_locked.x1) / 2, box_save_locked.y1 + 13,
                              "SAVE LOCKED");
    }

    blit_front(BufferMain, box_window.x1, box_window.y1, box_window.x2, box_window.y2);
    draw_mouse();

    empty_keypress_buffer();
    char filename_input[20] = "";
    int i = 0;
    get_left_mouse_click();
    get_right_mouse_click();
    char prev_filename_input[10] = "$%...%^&";
    while (true) {
        if (strcmp(prev_filename_input, filename_input) != 0) {
            strcpy(prev_filename_input, filename_input);

            int ex1 = box_window.x1 + 100;
            int ey1 = box_window.y1 + 30;
            int ex2 = box_window.x2 - 100;
            int ey2 = box_window.y1 + 55;
            BufferMain->fill_box(ex1, ey1, ex2, ey2, DialogPaletteId);
            Pabc2->write(BufferMain, 290, 250, filename_input);
            char tmp[40];
            strcpy(tmp, filename_input);
            tmp[i] = 0;
            Pabc2->write(BufferMain, 290 + Pabc1->len(tmp), 255, "-");
            blit_front(BufferMain, ex1, ey1, ex2, ey2);
        }
        while (keypress_in_buffer()) {
            int c = get_keypress();
            if (c == KEY_ESC) {
                return 0;
            }
            if (c == KEY_ENTER) {
                if (filename_input[0] == 0) {
                    continue;
                }
                strcat(filename_input, ".lev");
                char path[40];
                strcpy(path, "lev\\");
                strcat(path, filename_input);
                if (access(path, 0) == 0) {
                    if (dialog("File exists, overwrite?", filename_input, DIALOG_BUTTONS, "Yes", "No") == 1) {
                        return false;
                    }
                }
                Ptop->save(filename_input);
                strcpy(State->editor_filename, filename_input);
                LevelChanged = false;
                return true;
            }
            if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
                if (strlen(filename_input) >= 8) {
                    continue;
                }
                int filename_input_length = strlen(filename_input);
                for (int j = filename_input_length; j >= i; j--) {
                    filename_input[j + 1] = filename_input[j];
                }
                filename_input[i] = c;
                i++;
            }
            if (c == KEY_BACKSPACE) {
                if (filename_input[0] == 0 || i <= 0) {
                    continue;
                }
                int filename_input_length = strlen(filename_input);
                for (int j = i - 1; j < filename_input_length; j++) {
                    filename_input[j] = filename_input[j + 1];
                }
                i--;
            }
            if (c == KEY_DEL) {
                if (filename_input[0] == 0 || i >= (signed int)strlen(filename_input)) {
                    continue;
                }
                int filename_input_length = strlen(filename_input);
                for (int j = i; j < filename_input_length; j++) {
                    filename_input[j] = filename_input[j + 1];
                }
            }
            if (c == KEY_LEFT && i > 0) {
                i--;
                prev_filename_input[0] = 0;
            }
            if (c == KEY_RIGHT && i < (signed int)strlen(filename_input)) {
                i++;
                prev_filename_input[0] = 0;
            }
        }

        if (get_right_mouse_click()) {
            return false;
        }

        if (get_left_mouse_click()) {
            int mouse_x = 0, mouse_y = 0;
            get_mouse_position(&mouse_x, &mouse_y);
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
            if (is_in_box(mouse_x, mouse_y, box_save)) {
                if (filename_input[0] == 0) {
                    continue;
                }
                strcat(filename_input, ".lev");
                char path[40];
                strcpy(path, "lev\\");
                strcat(path, filename_input);
                if (access(path, 0) == 0) {
                    if (dialog("File exists, overwrite?", filename_input, DIALOG_BUTTONS, "Yes", "No") == 1) {
                        return false;
                    }
                }
                Ptop->save(filename_input);
                strcpy(State->editor_filename, filename_input);
                LevelChanged = false;
                return true;
            }
            if (locked_option && is_in_box(mouse_x, mouse_y, box_save_locked)) {
                if (filename_input[0] == 0) {
                    continue;
                }
                strcat(filename_input, ".lev");
                if (strcmpi(filename_input, State->editor_filename) == 0) {
                    dialog("You must give a name that is different from the name of the edited file!");
                    return false;
                }
                if (dialog("WARNING: The file you save will be locked. You won't be able to load it into the editor!",
                           "You should save a locked file only if you want to give it to somebody",
                           "and don't want him/her to modify your level file.",
                           "It is recommended that you save and keep the original (not locked) file",
                           "in case you want to modify it.",
                           "After saving the file, the name of the content of the editor will remain the original.", "",
                           "Do you want to continue?", DIALOG_BUTTONS, "Yes", "No") == 1) {
                    return false;
                }
                char path[40];
                strcpy(path, "lev\\");
                strcat(path, filename_input);
                if (access(path, 0) == 0) {
                    if (dialog("File exists, overwrite?", filename_input, DIALOG_BUTTONS, "Yes", "No") == 1) {
                        return false;
                    }
                }
                Ptop->locked = true;
                Ptop->save(filename_input);
                Ptop->locked = false;
                return true;
            }
        }
        int mouse_x = 0, mouse_y = 0;
        get_mouse_position(&mouse_x, &mouse_y);
        if (mouse_x != MouseX && mouse_y != MouseY) {
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
        }
    }
}

// Draw a borderless box with background color and centered text
// Optionally add '_' to the end of the string to be prompting for input
static void draw_textbox_centered(pic8* ppic, box abox, unsigned char fill_id, const char* text, bool add_underline) {
    ppic->fill_box(abox.x1 + 1, abox.y1 + 1, abox.x2 - 1, abox.y2 - 1, fill_id);
    if (add_underline) {
        int len = Pabc2->len(text);
        int x = (abox.x1 + abox.x2) / 2 - len / 2 - 6 / 2;
        Pabc2->write(ppic, x, (abox.y1 + abox.y2) / 2 + 5, text);
        // Draw the '_' after the text
        for (int i = 0; i < 6; i++) {
            ppic->ppixel(x + len + 1 + i, (abox.y1 + abox.y2) / 2 + 4, 0);
        }
    } else {
        Pabc2->write_centered(ppic, (abox.x1 + abox.x2) / 2, (abox.y1 + abox.y2) / 2 + 5, text);
    }
}

// Draw a borderless box with background color and left-justified text
static void draw_textbox_left(pic8* ppic, box abox, unsigned char fill_id, const char* text) {
    ppic->fill_box(abox.x1 + 1, abox.y1 + 1, abox.x2 - 1, abox.y2 - 1, fill_id);
    Pabc2->write(ppic, abox.x1 + 2, (abox.y1 + abox.y2) / 2 + 5, text);
}

static unsigned char LgrPaletteMap[256];

// Create a map converting from LGR palette ID to Editor palette ID
// The Editor palette contains a 64-color "true color" RGB222 palette located from 64-127
// in the form 0-63 -> 0x00RRGGBB
static void create_lgr_palette_map(unsigned char* ppal) {
    for (int i = 0; i < 256; i++) {
        int val_r = ppal[i * 3 + 0];
        int val_g = ppal[i * 3 + 1];
        int val_b = ppal[i * 3 + 2];
        val_r >>= 4;
        val_g >>= 4;
        val_b >>= 4;
        int val_sum = (val_r << 4) + (val_g << 2) + (val_b << 0);
        if (val_sum < 0 || val_sum >= 64) {
            internal_error("create_lgr_palette_map val_sum");
        }
        LgrPaletteMap[i] = val_sum + 64;
    }
}

// When choosing a sprite, preview the sprite
static void preview_picture(pic8* pdest, picture* ppicture, int x, int y) {
    if (x < 0 || y < 0 || x >= pdest->getxsize() || y >= pdest->getysize()) {
        internal_error("preview_picture out of bounds");
    }
    int xsize = ppicture->width;
    int ysize = ppicture->height;
    bool possibly_out_of_bounds = false;
    if (x + xsize > pdest->getxsize()) {
        xsize = pdest->getxsize() - x;
        possibly_out_of_bounds = true;
    }
    if (y + ysize > pdest->getysize()) {
        ysize = pdest->getysize() - y;
    }
    int offset = 0;
    unsigned char* pdata = ppicture->compressed_data;
    for (int i = y; i < y + ysize; i++) {
        unsigned char* prow = pdest->getptr(i) + x;
        int j = 0;
        while (true) {
            int skip = (pdata[offset] << 8) + pdata[offset + 1];
            offset += 2;
            if (skip > LGR_PICTURE_MAX_LENGTH) {
                // End of row marker
                break;
            }
            j += skip;
            int count = (pdata[offset] << 8) + pdata[offset + 1];
            offset += 2;
            if (possibly_out_of_bounds) {
                for (int j_offset = 0; j_offset < count; j_offset++) {
                    if (j + j_offset < xsize) {
                        prow[j + j_offset] = LgrPaletteMap[pdata[offset + j_offset]];
                    }
                }
            } else {
                for (int j_offset = 0; j_offset < count; j_offset++) {
                    prow[j + j_offset] = LgrPaletteMap[pdata[offset + j_offset]];
                }
            }
            j += count;
            offset += count;
        }
    }
}

// When choosing a texture/mask, preview the texture/mask combo
static void preview_texture(pic8* pdest, texture* ptexture, mask* pmask, int x, int y) {
    if (x < 0 || y < 0 || x >= pdest->getxsize() || y >= pdest->getysize()) {
        internal_error("preview_texture out of bounds");
    }
    pic8* psource = ptexture->ppic;
    int ysize = pmask->height;
    if (y + ysize > pdest->getysize()) {
        ysize = pdest->getysize() - y;
    }
    int offset = 0;
    int texture_width = psource->getxsize();
    for (int i = y; i < y + ysize; i++) {
        unsigned char* pd_row = pdest->getptr(i) + x;
        unsigned char* ps_row = psource->getptr((i - y) % psource->getysize());
        int source_x = 0;
        int dest_x = x;
        while (pmask->compressed_data[offset].type != MASK_ENCODING_END_OF_LINE) {
            if (pmask->compressed_data[offset].type == MASK_ENCODING_SOLID) {
                for (int j = 0; j < pmask->compressed_data[offset].length; j++) {
                    if (dest_x < SCREEN_WIDTH) {
                        *pd_row = LgrPaletteMap[ps_row[source_x]];
                    }
                    pd_row += 1;
                    source_x += 1;
                    source_x %= texture_width;
                    dest_x += 1;
                }
            } else {
                pd_row += pmask->compressed_data[offset].length;
                source_x += pmask->compressed_data[offset].length;
                source_x %= texture_width;
                dest_x += pmask->compressed_data[offset].length;
            }
            offset += 1;
        }
        offset += 1;
    }
}

// Pop-up allowing you to choose a picture, texture or mask.
static void editor_window_select_sprite_name(char* picturename, char* texturename, char* maskname, int prompt_type) {
    char* name = nullptr;
    int asset_count = 0;
    if (prompt_type == 1) {
        name = picturename;
        asset_count = Plgr->picture_count;
    }
    if (prompt_type == 2) {
        name = texturename;
        asset_count = Plgr->texture_count;
    }
    if (prompt_type == 3) {
        name = maskname;
        asset_count = Plgr->mask_count;
    }
    if (!name) {
        internal_error("editor_window_select_sprite_name !name");
    }
    if (asset_count < 1) {
        return;
    }
    if (strlen(name) > 8) {
        internal_error("editor_window_select_sprite_name strlen(name) > 8");
    }
    char prev_name[10];
    strcpy(prev_name, name);
    int list_selection = 0;
    for (int i = 0; i < asset_count; i++) {
        if (prompt_type == 1) {
            if (strcmpi(Plgr->pictures[i].name, name) == 0) {
                list_selection = i;
            }
        }
        if (prompt_type == 2) {
            if (strcmpi(Plgr->textures[i].name, name) == 0) {
                list_selection = i;
            }
        }
        if (prompt_type == 3) {
            if (strcmpi(Plgr->masks[i].name, name) == 0) {
                list_selection = i;
            }
        }
    }
    if (list_selection == 0) {
        if (prompt_type == 1) {
            strcpy(name, Plgr->pictures[0].name);
        }
        if (prompt_type == 2) {
            strcpy(name, Plgr->textures[0].name);
        }
        if (prompt_type == 3) {
            strcpy(name, Plgr->masks[0].name);
        }
    }

    int list_box_height = 10;
    int dy = 20;
    int x1 = 200;
    int y1 = 100;
    int x2 = 401;
    int y2 = 174 + list_box_height * dy;
    int lx1 = x1 + 10;
    int ly1 = y1 + 37;
    int lx2 = lx1 + 100;
    int ly2 = ly1 + list_box_height * dy;

    box box_up = {x1 + 10, y1 + 11, x1 + 110, y1 + 31};
    box box_down = {x1 + 10, y2 - 30, x1 + 110, y2 - 10};
    box box_cancel = {x1 + 121, (y2 + y1) / 2 - 10, x1 + 121 + 70, (y2 + y1) / 2 + 10};

    int list_viewpoint = 0;
    int list_prev_viewpoint = -1;
    int list_prev_selection = 0;
    empty_keypress_buffer();
    int preview_x2 = 0;
    int preview_y2 = 0;
    erase_mouse();
    blit8(BufferBall, BufferMain);
    draw_mouse();
    get_left_mouse_click();
    while (true) {
        while (keypress_in_buffer()) {
            int c = get_keypress();
            if (c == KEY_ESC) {
                strcpy(name, prev_name);
                return;
            }
            if (c == KEY_ENTER) {
                adjust_selection_box(&list_selection, &list_viewpoint, asset_count, list_box_height);
                if (prompt_type == 1) {
                    strcpy(name, Plgr->pictures[list_selection].name);
                }
                if (prompt_type == 2) {
                    strcpy(name, Plgr->textures[list_selection].name);
                }
                if (prompt_type == 3) {
                    strcpy(name, Plgr->masks[list_selection].name);
                }
                return;
            }
            if (c == KEY_UP) {
                list_selection--;
            }
            if (c == KEY_PGUP) {
                list_selection -= list_box_height - 1;
            }
            if (c == KEY_DOWN) {
                list_selection++;
            }
            if (c == KEY_PGDOWN) {
                list_selection += list_box_height - 1;
            }
        }

        if (get_left_mouse_click()) {
            int mouse_x = 0, mouse_y = 0;
            get_mouse_position(&mouse_x, &mouse_y);
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
            if (is_in_box(mouse_x, mouse_y, box_down)) {
                list_selection += list_box_height - 1;
            }
            if (is_in_box(mouse_x, mouse_y, box_up)) {
                list_selection -= list_box_height - 1;
            }
            if (is_in_box(mouse_x, mouse_y, box_cancel)) {
                strcpy(name, prev_name);
                return;
            }
            if (mouse_x > lx1 && mouse_x < lx2 && mouse_y > ly1 && mouse_y < ly2) {
                if (mouse_y < ly1 + dy * list_box_height) {
                    int index = (mouse_y - ly1) / dy;
                    index += list_viewpoint;
                    if (index < asset_count) {
                        if (prompt_type == 1) {
                            strcpy(name, Plgr->pictures[index].name);
                        }
                        if (prompt_type == 2) {
                            strcpy(name, Plgr->textures[index].name);
                        }
                        if (prompt_type == 3) {
                            strcpy(name, Plgr->masks[index].name);
                        }
                        return;
                    }
                }
            }
        }
        adjust_selection_box(&list_selection, &list_viewpoint, asset_count, list_box_height);
        if (list_viewpoint != list_prev_viewpoint || list_selection != list_prev_selection) {
            if (prompt_type == 1) {
                strcpy(name, Plgr->pictures[list_selection].name);
            }
            if (prompt_type == 2) {
                strcpy(name, Plgr->textures[list_selection].name);
            }
            if (prompt_type == 3) {
                strcpy(name, Plgr->masks[list_selection].name);
            }
            erase_mouse();
            // Erase preview picture
            blit8(BufferMain, BufferBall, 0, 0, 0, 0, preview_x2, preview_y2);
            if (picturename[0] && (texturename[0] || maskname[0])) {
                internal_error("editor_window_select_sprite_name too many names");
            }
            if (picturename[0]) {
                int picture_index = Plgr->get_picture_index(picturename);
                if (picture_index < 0) {
                    internal_error("editor_window_select_sprite_name picture_index < 0");
                }
                picture* ppicture = &Plgr->pictures[picture_index];
                preview_picture(BufferMain, ppicture, 10, 10);
                preview_x2 = 10 + ppicture->width - 1;
                preview_y2 = 10 + ppicture->height - 1;
            }
            if (texturename[0] && maskname[0]) {
                int index = Plgr->get_texture_index(texturename);
                if (index < 0) {
                    internal_error("editor_window_select_sprite_name texture index < 0");
                }
                texture* ptexture = &Plgr->textures[index];
                index = Plgr->get_mask_index(maskname);
                if (index < 0) {
                    internal_error("editor_window_select_sprite_name mask index < 0");
                }
                mask* pmask = &Plgr->masks[index];
                preview_texture(BufferMain, ptexture, pmask, 10, 10);
                preview_x2 = 10 + pmask->width - 1;
                preview_y2 = 10 + pmask->height - 1;
            }
            render_box(BufferMain, x1, y1, x2, y2, DialogPaletteId, DialogBorderPaletteId);
            render_box(BufferMain, lx1, ly1, lx2, ly2, EditorListPaletteId, DialogBorderPaletteId);
            // TODO This line differs from editor_window_open: maybe one of them has a bug, but I didn't analyze this
            for (int i = 0; i < list_box_height && i + list_viewpoint < asset_count; i++) {
                if (i + list_viewpoint == list_selection) {
                    BufferMain->fill_box(lx1 + 1, ly1 + i * dy + 1, lx2 - 1, ly1 + (i + 1) * dy - 1,
                                         EditorListSelectedPaletteId);
                }
                if (prompt_type == 1) {
                    Pabc2->write(BufferMain, lx1 + 3, ly1 + 15 + i * dy, Plgr->pictures[i + list_viewpoint].name);
                }
                if (prompt_type == 2) {
                    Pabc2->write(BufferMain, lx1 + 3, ly1 + 15 + i * dy, Plgr->textures[i + list_viewpoint].name);
                }
                if (prompt_type == 3) {
                    Pabc2->write(BufferMain, lx1 + 3, ly1 + 15 + i * dy, Plgr->masks[i + list_viewpoint].name);
                }
                if (prompt_type == 1 || prompt_type == 2) {
                    char details[20];
                    int default_distance = 0;
                    if (prompt_type == 1) {
                        default_distance = Plgr->pictures[i + list_viewpoint].default_distance;
                    } else {
                        default_distance = Plgr->textures[i + list_viewpoint].default_distance;
                    }
                    sprintf(details, "%d", default_distance);
                    Pabc2->write(BufferMain, lx1 + 67, ly1 + 15 + i * dy, details);
                    LgrClipping default_clipping = (LgrClipping)NULL;
                    if (prompt_type == 1) {
                        default_clipping = Plgr->pictures[i + list_viewpoint].default_clipping;
                    } else {
                        default_clipping = Plgr->textures[i + list_viewpoint].default_clipping;
                    }
                    strcpy(details, "U");
                    if (default_clipping == CLIP_GROUND) {
                        strcpy(details, "G");
                    }
                    if (default_clipping == CLIP_SKY) {
                        strcpy(details, "S");
                    }
                    Pabc2->write(BufferMain, lx1 + 92, ly1 + 15 + i * dy, details);
                }
            }
            render_box(BufferMain, box_up, ButtonPaletteId, DialogBorderPaletteId);
            draw_arrow(BufferMain, box_up, DialogBorderPaletteId, true);
            render_box(BufferMain, box_down, ButtonPaletteId, DialogBorderPaletteId);
            draw_arrow(BufferMain, box_down, DialogBorderPaletteId, false);
            render_box(BufferMain, box_cancel, ButtonPaletteId, DialogBorderPaletteId);
            Pabc2->write_centered(BufferMain, (box_cancel.x1 + box_cancel.x2) / 2, box_cancel.y1 + 15, "CANCEL");

            blit_front(BufferMain);
            draw_mouse();

            list_prev_viewpoint = list_viewpoint;
            list_prev_selection = list_selection;
        }
        int mouse_x = 0, mouse_y = 0;
        get_mouse_position(&mouse_x, &mouse_y);
        if (mouse_x != MouseX && mouse_y != MouseY) {
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
        }
    }
}

// Create picture right-click
void editor_window_choose_sprite() {
    if (!Plgr) {
        internal_error("editor_window_choose_sprite !Plgr!");
    }
    create_lgr_palette_map(Plgr->palette);

    invalidate_editor_gui_and_canvas();

    char tmp[10] = "";
    char picturename[10];
    char texturename[10];
    char maskname[10];
    strcpy(picturename, Plgr->selected_picture_name);
    strcpy(texturename, Plgr->selected_texture_name);
    strcpy(maskname, Plgr->selected_mask_name);

    int x1 = 160;
    int y1 = 100;
    int x2 = 390;
    int y2 = y1 + 185;

    int text_x1 = x1 + 120;
    box box_picture = {text_x1, y1 + 40, text_x1 + 100, y1 + 60};
    box box_texture = {text_x1, y1 + 70, text_x1 + 100, y1 + 90};
    box box_mask = {text_x1, y1 + 100, text_x1 + 100, y1 + 120};

    box box_ok = {x1 + 50, y2 - 30, x1 + 100, y2 - 10};
    box box_cancel = {x1 + 130, y2 - 30, x1 + 180, y2 - 10};

    empty_keypress_buffer();
    get_left_mouse_click();
    bool rerender = true; // OBJDIFF: insigificant - stack order wrong rerender<->y2
    while (true) {
        while (keypress_in_buffer()) {
            int c = get_keypress();
            if (c == KEY_ESC) {
                return;
            }
            if (c == KEY_ENTER) {
                strcpy(Plgr->selected_picture_name, picturename);
                strcpy(Plgr->selected_texture_name, texturename);
                strcpy(Plgr->selected_mask_name, maskname);
                return;
            }
        }
        if (get_left_mouse_click()) {
            int mouse_x = 0, mouse_y = 0;
            get_mouse_position(&mouse_x, &mouse_y);
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
            if (is_in_box(mouse_x, mouse_y, box_ok)) {
                strcpy(Plgr->selected_picture_name, picturename);
                strcpy(Plgr->selected_texture_name, texturename);
                strcpy(Plgr->selected_mask_name, maskname);
                return;
            }
            if (is_in_box(mouse_x, mouse_y, box_cancel)) {
                return;
            }
            if (is_in_box(mouse_x, mouse_y, box_picture)) {
                editor_window_select_sprite_name(picturename, tmp, tmp, 1);
                erase_mouse();
                blit8(BufferMain, BufferBall);
                blit_front(BufferMain);
                draw_mouse();
                if (picturename[0]) {
                    texturename[0] = maskname[0] = 0;
                }
                rerender = true;
            }
            if (is_in_box(mouse_x, mouse_y, box_texture)) {
                editor_window_select_sprite_name(tmp, texturename, maskname, 2);
                erase_mouse();
                blit8(BufferMain, BufferBall);
                blit_front(BufferMain);
                draw_mouse();
                if (texturename[0]) {
                    picturename[0] = 0;
                }
                rerender = true;
            }
            if (is_in_box(mouse_x, mouse_y, box_mask)) {
                editor_window_select_sprite_name(tmp, texturename, maskname, 3);
                erase_mouse();
                blit8(BufferMain, BufferBall);
                blit_front(BufferMain);
                draw_mouse();
                if (maskname[0]) {
                    picturename[0] = 0;
                }
                rerender = true;
            }
        }
        if (rerender) {
            rerender = false;
            erase_mouse();

            render_box(BufferMain, x1, y1, x2, y2, DialogPaletteId, DialogBorderPaletteId);
            Pabc2->write_centered(BufferMain, (x1 + x2) / 2, y1 + 20, "Choose picture");
            render_box(BufferMain, box_ok, ButtonPaletteId, DialogBorderPaletteId);
            render_box(BufferMain, box_cancel, ButtonPaletteId, DialogBorderPaletteId);
            Pabc2->write_centered(BufferMain, (box_ok.x1 + box_ok.x2) / 2, box_ok.y1 + 15, "OK");
            Pabc2->write_centered(BufferMain, (box_cancel.x1 + box_cancel.x2) / 2, box_cancel.y1 + 15, "CANCEL");

            int label_x1 = x1 + 8;
            Pabc2->write(BufferMain, label_x1, box_picture.y1 + 15, "Normal Picture:");
            render_box(BufferMain, box_picture, ClickBoxPaletteId, DialogBorderPaletteId);
            draw_textbox_left(BufferMain, box_picture, ClickBoxPaletteId, picturename);
            Pabc2->write(BufferMain, label_x1, box_texture.y1 + 15, "Texture:");
            render_box(BufferMain, box_texture, ClickBoxPaletteId, DialogBorderPaletteId);
            draw_textbox_left(BufferMain, box_texture, ClickBoxPaletteId, texturename);
            Pabc2->write(BufferMain, label_x1, box_mask.y1 + 15, "Mask:");
            render_box(BufferMain, box_mask, ClickBoxPaletteId, DialogBorderPaletteId);
            draw_textbox_left(BufferMain, box_mask, ClickBoxPaletteId, maskname);

            blit_front(BufferMain);
            draw_mouse();
        }
        int mouse_x = 0, mouse_y = 0;
        get_mouse_position(&mouse_x, &mouse_y);
        if (mouse_x != MouseX && mouse_y != MouseY) {
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
        }
    }
}

// Choose an lgr file
bool editor_window_choose_lgr(char* lgrname) {
    invalidate_editor_gui_and_canvas();
    blit8(BufferBall, BufferMain);
    if (!EditorListBuffer) {
        EditorListBuffer = new char[EditorListMaxLength * 10 + 100];
        if (!EditorListBuffer) {
            internal_error("EditorListBuffer out of memory!");
        }
    }
    for (int i = 0; i < EditorListMaxLength * 10 + 10; i++) {
        EditorListBuffer[i] = 0;
    }
    char filename[20];
    bool done = find_first("lgr\\*.lgr", filename);
    int list_length = 0;
    while (!done) {
        if (strlen(filename) > 14) {
            internal_error("editor_window_choose_lgr strlen(filename) > 14");
        }
        char* plist = &EditorListBuffer[list_length * 10];
        strcpy(plist, filename);
        int i = 0;
        while (plist[i] != '.') {
            if (!plist[i]) {
                internal_error("editor_window_choose_lgr lgr missing dot: ", plist);
            }
            i++;
        }
        plist[i] = 0;
        if (strlen(plist) > 8) {
            internal_error("editor_window_choose_lgr strlen(plist) > 8");
        }

        done = find_next(filename);
        list_length++;
        if (list_length >= EditorListMaxLength) {
            dialog("Number of files > " EDITOR_LIST_MAX_LENGTH_STRING " in Pick LGR File dialog box!",
                   "Could not load all the files!");
            done = true;
        }
    }
    find_close();
    if (list_length < 1) {
        external_error("There are no LGR files (*.lgr) in the LGR directory!");
    }

    sort_external_levels(list_length);

    int list_selection = 0;
    for (int i = 0; i < list_length; i++) {
        if (strcmpi(&EditorListBuffer[i * 10], lgrname) == 0) {
            list_selection = i;
        }
    }

    // Draw and await input
    int list_box_height = 10;
    int dy = 20;
    int x1 = 200;
    int y1 = 100;
    int x2 = 401;
    int bottom_margin = 40;
    int y2 = 174 + list_box_height * dy + bottom_margin;
    int lx1 = x1 + 10;
    int ly1 = y1 + 37;
    int lx2 = lx1 + 100;
    int ly2 = ly1 + list_box_height * dy;

    box box_up = {x1 + 10, y1 + 11, x1 + 110, y1 + 31};
    box box_down = {x1 + 10, y2 - 30 - bottom_margin, x1 + 110, y2 - 10 - bottom_margin};
    box box_cancel = {x1 + 121, (y2 + y1) / 2 - 10, x1 + 121 + 70, (y2 + y1) / 2 + 10};

    int list_viewpoint = 0;
    int list_prev_viewpoint = -1;
    int list_prev_selection = 0;
    empty_keypress_buffer();
    get_left_mouse_click();
    while (true) {
        while (keypress_in_buffer()) {
            int c = get_keypress();
            if (c == KEY_ESC) {
                return false;
            }
            if (c == KEY_ENTER) {
                adjust_selection_box(&list_selection, &list_viewpoint, list_length, list_box_height);
                strcpy(lgrname, &EditorListBuffer[list_selection * 10]);
                return true;
            }
            if (c == KEY_UP) {
                list_selection--;
            }
            if (c == KEY_PGUP) {
                list_selection -= list_box_height - 1;
            }
            if (c == KEY_DOWN) {
                list_selection++;
            }
            if (c == KEY_PGDOWN) {
                list_selection += list_box_height - 1;
            }
        }
        if (get_left_mouse_click()) {
            int mouse_x = 0, mouse_y = 0;
            get_mouse_position(&mouse_x, &mouse_y);
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
            if (is_in_box(mouse_x, mouse_y, box_down)) {
                list_selection += list_box_height - 1;
            }
            if (is_in_box(mouse_x, mouse_y, box_up)) {
                list_selection -= list_box_height - 1;
            }
            if (is_in_box(mouse_x, mouse_y, box_cancel)) {
                return false;
            }
            if (mouse_x > lx1 && mouse_x < lx2 && mouse_y > ly1 && mouse_y < ly2) {
                if (mouse_y < ly1 + dy * list_box_height) {
                    int index = (mouse_y - ly1) / dy;
                    index += list_viewpoint;
                    if (index < list_length) {
                        strcpy(lgrname, &EditorListBuffer[index * 10]);
                        return true;
                    }
                }
            }
        }
        adjust_selection_box(&list_selection, &list_viewpoint, list_length, list_box_height);
        if (list_viewpoint != list_prev_viewpoint || list_selection != list_prev_selection) {
            erase_mouse();
            render_box(BufferMain, x1, y1, x2, y2, DialogPaletteId, DialogBorderPaletteId);
            render_box(BufferMain, lx1, ly1, lx2, ly2, EditorListPaletteId, DialogBorderPaletteId);
            for (int i = 0; i < list_box_height && i < list_length; i++) {
                if (i + list_viewpoint == list_selection) {
                    BufferMain->fill_box(lx1 + 1, ly1 + i * dy + 1, lx2 - 1, ly1 + (i + 1) * dy - 1,
                                         EditorListSelectedPaletteId);
                }
                Pabc2->write(BufferMain, lx1 + 3, ly1 + 15 + i * dy, &EditorListBuffer[(i + list_viewpoint) * 10]);
            }
            render_box(BufferMain, box_up, ButtonPaletteId, DialogBorderPaletteId);
            draw_arrow(BufferMain, box_up, DialogBorderPaletteId, true);
            render_box(BufferMain, box_down, ButtonPaletteId, DialogBorderPaletteId);
            draw_arrow(BufferMain, box_down, DialogBorderPaletteId, false);
            render_box(BufferMain, box_cancel, ButtonPaletteId, DialogBorderPaletteId);
            Pabc2->write_centered(BufferMain, (box_cancel.x1 + box_cancel.x2) / 2, box_cancel.y1 + 15, "CANCEL");

            char tmp[50];
            strcpy(tmp, lgrname);
            Pabc2->write_centered(BufferMain, (x1 + x2) / 2, y2 - 32, "Original LGR file:");
            Pabc2->write_centered(BufferMain, (x1 + x2) / 2, y2 - 18, tmp);

            blit_front(BufferMain, x1, y1, x2, y2);
            draw_mouse();

            list_prev_viewpoint = list_viewpoint;
            list_prev_selection = list_selection;
        }
        int mouse_x = 0, mouse_y = 0;
        get_mouse_position(&mouse_x, &mouse_y);
        if (mouse_x != MouseX && mouse_y != MouseY) {
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
        }
    }
}

// Picture Properties -> Distance prompt
static int prompt_distance(pic8* pdest, box abox, int distance) {
    erase_mouse();
    empty_keypress_buffer();
    bool rerender = true;
    int original_distance = distance;
    while (true) {
        if (rerender) {
            rerender = false;
            char tmp[10];
            sprintf(tmp, "%d", distance);
            draw_textbox_centered(pdest, abox, EditorListPaletteId, tmp, true);
            blit_front(pdest, abox.x1, abox.y1, abox.x2, abox.y2);
        }
        int c = get_keypress();
        if (c == KEY_ESC) {
            draw_mouse();
            return original_distance;
        }
        if (c == KEY_ENTER) {
            draw_mouse();
            return distance;
        }
        if ((c >= '0' && c <= '9') && distance < 100) {
            distance *= 10;
            distance += c - '0';
            rerender = true;
        }
        if (c == KEY_BACKSPACE && distance > 0) {
            distance /= 10;
            rerender = true;
        }
    }
}

// Picture Properties -> Clipping prompt
static LgrClipping prompt_clipping(pic8* pdest, box abox, LgrClipping clipping) {
    erase_mouse();
    draw_textbox_centered(pdest, abox, ClickBoxPaletteId, "", true);
    blit_front(pdest, abox.x1, abox.y1, abox.x2, abox.y2);
    empty_keypress_buffer();
    while (true) {
        int c = get_keypress();
        if (c == KEY_ESC) {
            draw_mouse();
            return clipping;
        }
        if (c == 'u' || c == 'U') {
            draw_mouse();
            return CLIP_UNCLIPPED;
        }
        if (c == 'g' || c == 'G') {
            draw_mouse();
            return CLIP_GROUND;
        }
        if (c == 's' || c == 'S') {
            draw_mouse();
            return CLIP_SKY;
        }
    }
}

// Set picture properties
void editor_window_set_sprite_properties(sprite* psp) {
    invalidate_editor_gui_and_canvas();

    int x1 = 200;
    int y1 = 100;
    int x2 = 442;
    int y2 = 300;
    box box_ok = {x1 + 32, y2 - 30, x1 + 102, y2 - 10};
    box box_cancel = {x1 + 135, y2 - 30, x1 + 205, y2 - 10};
    box box_distance = {x1 + 102, y1 + 118, x1 + 136, y1 + 134};
    box box_clipping = {x1 + 181, y1 + 118, x1 + 215, y1 + 134};

    bool rerender = true;
    get_left_mouse_click();
    int distance = psp->distance;
    LgrClipping clipping = psp->clipping;
    while (true) {
        while (keypress_in_buffer()) {
            int c = get_keypress();
            if (c == KEY_ESC) {
                return;
            }
            if (c == KEY_ENTER) {
                if (psp->distance != distance || psp->clipping != clipping) {
                    LevelChanged = true;
                }
                psp->distance = distance;
                psp->clipping = clipping;
                return;
            }
        }
        if (get_left_mouse_click()) {
            int mouse_x = 0, mouse_y = 0;
            get_mouse_position(&mouse_x, &mouse_y);
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
            if (is_in_box(mouse_x, mouse_y, box_ok)) {
                if (psp->distance != distance || psp->clipping != clipping) {
                    LevelChanged = true;
                }
                psp->distance = distance;
                psp->clipping = clipping;
                return;
            }
            if (is_in_box(mouse_x, mouse_y, box_cancel)) {
                return;
            }
            if (is_in_box(mouse_x, mouse_y, box_distance)) {
                distance = prompt_distance(BufferMain, box_distance, distance);
                rerender = true;
            }
            if (is_in_box(mouse_x, mouse_y, box_clipping)) {
                clipping = prompt_clipping(BufferMain, box_clipping, clipping);
                rerender = true;
            }
        }
        if (rerender) {
            rerender = false;
            erase_mouse();

            render_box(BufferMain, x1, y1, x2, y2, DialogPaletteId, DialogBorderPaletteId);

            render_box(BufferMain, box_ok, ButtonPaletteId, DialogBorderPaletteId);
            render_box(BufferMain, box_cancel, ButtonPaletteId, DialogBorderPaletteId);
            Pabc2->write_centered(BufferMain, (box_ok.x1 + box_ok.x2) / 2, box_ok.y1 + 15, "OK");
            Pabc2->write_centered(BufferMain, (box_cancel.x1 + box_cancel.x2) / 2, box_cancel.y1 + 15, "CANCEL");

            Pabc2->write_centered(BufferMain, (x1 + x2) / 2, y1 + 15, "Set Picture Properties");
            if (psp->picture_name[0]) {
                Pabc2->write_centered(BufferMain, (x1 + x2) / 2, y1 + 45, psp->picture_name);
            } else {
                Pabc2->write_centered(BufferMain, (x1 + x2) / 2, y1 + 34, psp->texture_name);
                Pabc2->write_centered(BufferMain, (x1 + x2) / 2, y1 + 56, psp->mask_name);
            }

            Pabc2->write(BufferMain, x1 + 92, y1 + 76, "Distance");
            Pabc2->write(BufferMain, x1 + 172, y1 + 76, "Clipping");
            Pabc2->write(BufferMain, x1 + 12, y1 + 100, "Default:");
            int default_distance = -1;
            LgrClipping default_clipping = (LgrClipping)-1;
            if (psp->picture_name[0]) {
                int index = Plgr->get_picture_index(psp->picture_name);
                if (index < 0) {
                    internal_error("editor_window_set_sprite_properties picture index < 0");
                }
                default_distance = Plgr->pictures[index].default_distance;
                default_clipping = Plgr->pictures[index].default_clipping;
            }
            if (psp->texture_name[0]) {
                int index = Plgr->get_texture_index(psp->texture_name);
                if (index < 0) {
                    internal_error("editor_window_set_sprite_properties texture index < 0");
                }
                default_distance = Plgr->textures[index].default_distance;
                default_clipping = Plgr->textures[index].default_clipping;
            }
            char tmp[10];
            if (default_distance >= 0) {
                sprintf(tmp, "%d", default_distance);
            } else {
                sprintf(tmp, "-");
            }
            Pabc2->write_centered(BufferMain, x1 + 119, y1 + 100, tmp);
            strcpy(tmp, "U");
            if (default_clipping < 0) {
                strcpy(tmp, "-");
            }
            if (default_clipping == CLIP_GROUND) {
                strcpy(tmp, "G");
            }
            if (default_clipping == CLIP_SKY) {
                strcpy(tmp, "S");
            }
            Pabc2->write_centered(BufferMain, x1 + 198, y1 + 100, tmp);

            Pabc2->write(BufferMain, x1 + 12, y1 + 130, "Current:");

            render_box(BufferMain, box_distance, ClickBoxPaletteId, DialogPaletteId);
            sprintf(tmp, "%d", distance);
            draw_textbox_centered(BufferMain, box_distance, ClickBoxPaletteId, tmp, false);
            Pabc2->write_centered(BufferMain, x1 + 119, box_distance.y2 + 14, "(1-999)");

            render_box(BufferMain, box_clipping, ClickBoxPaletteId, DialogPaletteId);
            strcpy(tmp, "U");
            if (clipping == CLIP_GROUND) {
                strcpy(tmp, "G");
            }
            if (clipping == CLIP_SKY) {
                strcpy(tmp, "S");
            }
            draw_textbox_centered(BufferMain, box_clipping, ClickBoxPaletteId, tmp, false);
            Pabc2->write_centered(BufferMain, x1 + 198, box_clipping.y2 + 14, "(U, S, G)");

            blit_front(BufferMain, x1, y1, x2, y2);
            draw_mouse();
        }
        int mouse_x = 0, mouse_y = 0;
        get_mouse_position(&mouse_x, &mouse_y);
        if (mouse_x != MouseX && mouse_y != MouseY) {
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
        }
    }
}

// Set polygon properties (grass)
void editor_window_set_polygon_properties(polygon* ppoly) {
    invalidate_editor_gui_and_canvas();

    int x1 = 200;
    int y1 = 100;
    int x2 = 384;
    int y2 = 200;
    box box_ok = {x1 + 12, y2 - 30, x1 + 82, y2 - 10};
    box box_cancel = {x1 + 103, y2 - 30, x1 + 173, y2 - 10};
    int grass_x = x1 + 132;
    box box_grass = {grass_x, y1 + 35, grass_x + 30, y1 + 55};

    bool rerender = true;
    get_left_mouse_click();
    int is_grass = ppoly->is_grass;
    while (true) {
        while (keypress_in_buffer()) {
            int c = get_keypress();
            if (c == KEY_ESC) {
                return;
            }
            if (c == KEY_ENTER) {
                if (ppoly->is_grass != is_grass) {
                    LevelChanged = true;
                }
                ppoly->is_grass = is_grass;
                return;
            }
        }
        if (get_left_mouse_click()) {
            int mouse_x = 0, mouse_y = 0;
            get_mouse_position(&mouse_x, &mouse_y);
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
            if (is_in_box(mouse_x, mouse_y, box_ok)) {
                if (ppoly->is_grass != is_grass) {
                    LevelChanged = true;
                }
                ppoly->is_grass = is_grass;
                return;
            }
            if (is_in_box(mouse_x, mouse_y, box_cancel)) {
                return;
            }
            if (is_in_box(mouse_x, mouse_y, box_grass)) {
                is_grass = !is_grass;
                rerender = true;
            }
        }
        if (rerender) {
            rerender = false;
            erase_mouse();

            render_box(BufferMain, x1, y1, x2, y2, DialogPaletteId, DialogBorderPaletteId);
            Pabc2->write_centered(BufferMain, (x1 + x2) / 2, y1 + 15, "Set Polygon Properties");
            int xgrass = x1 + 18;
            Pabc2->write(BufferMain, xgrass, box_grass.y1 + 15, "Grass polygon:");

            render_box(BufferMain, box_grass, ClickBoxPaletteId, DialogBorderPaletteId);
            if (is_grass) {
                Pabc2->write_centered(BufferMain, (box_grass.x1 + box_grass.x2) / 2, box_grass.y1 + 15, "YES");
            } else {
                Pabc2->write_centered(BufferMain, (box_grass.x1 + box_grass.x2) / 2, box_grass.y1 + 15, "NO");
            }

            render_box(BufferMain, box_ok, ButtonPaletteId, DialogBorderPaletteId);
            render_box(BufferMain, box_cancel, ButtonPaletteId, DialogBorderPaletteId);
            Pabc2->write_centered(BufferMain, (box_ok.x1 + box_ok.x2) / 2, box_ok.y1 + 15, "OK");
            Pabc2->write_centered(BufferMain, (box_cancel.x1 + box_cancel.x2) / 2, box_cancel.y1 + 15, "CANCEL");

            blit_front(BufferMain, x1, y1, x2, y2);
            draw_mouse();
        }
        int mouse_x = 0, mouse_y = 0;
        get_mouse_position(&mouse_x, &mouse_y);
        if (mouse_x != MouseX && mouse_y != MouseY) {
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
        }
    }
}

// Set food properties
void editor_window_set_food_properties(const char* title, ObjectGravity* pgravity, int* panimation) {
    invalidate_editor_gui_and_canvas();

    int list_box_height = 5;
    int dy = 20;
    int x1 = 200;
    int y1 = 100;
    int x2 = 442;
    int y2 = y1 + 120 + list_box_height * dy;

    box box_cancel = {(x1 + x2) / 2 - 50, y2 - 30, (x1 + x2) / 2 + 50, y2 - 10};
    box box_animation = {x2 - 50, y2 - 56, x2 - 30, y2 - 36};

    int gravity_y1 = y1 + 38;
    int gravity_y2 = gravity_y1 + dy * list_box_height - 1;
    // Calculate the position of the first box only
    box box_gravity = {(x1 + x2) / 2 - 70, gravity_y1, (x1 + x2) / 2 + 70, gravity_y1 + dy};

    erase_mouse();
    render_box(BufferMain, x1, y1, x2, y2, DialogPaletteId, DialogBorderPaletteId);
    Pabc2->write_centered(BufferMain, (x1 + x2) / 2, y1 + 20, title);

    render_box(BufferMain, box_cancel, ButtonPaletteId, DialogBorderPaletteId);
    Pabc2->write_centered(BufferMain, (box_cancel.x1 + box_cancel.x2) / 2, box_cancel.y1 + 15, "Cancel");

    Pabc2->write(BufferMain, box_animation.x1 - 162, box_animation.y1 + 15, "Food anim number (1-9):");
    char tmp[20];
    sprintf(tmp, "%d", *panimation + 1);
    render_box(BufferMain, box_animation, ClickBoxPaletteId, DialogBorderPaletteId);
    Pabc2->write_centered(BufferMain, (box_animation.x1 + box_animation.x2) / 2, box_animation.y1 + 15, tmp);

    for (int i = 0; i < list_box_height; i++) {
        render_box(BufferMain, box_gravity, EditorListPaletteId, DialogBorderPaletteId);
        int text_x = (box_gravity.x1 + box_gravity.x2) / 2;
        int text_y = box_gravity.y1 + 15;
        switch ((ObjectGravity)i) {
        case GRAVITY_NONE:
            Pabc2->write_centered(BufferMain, text_x, text_y, "Normal Food");
            break;
        case GRAVITY_UP:
            Pabc2->write_centered(BufferMain, text_x, text_y, "Gravity Up");
            break;
        case GRAVITY_DOWN:
            Pabc2->write_centered(BufferMain, text_x, text_y, "Gravity Down");
            break;
        case GRAVITY_LEFT:
            Pabc2->write_centered(BufferMain, text_x, text_y, "Gravity Left");
            break;
        case GRAVITY_RIGHT:
            Pabc2->write_centered(BufferMain, text_x, text_y, "Gravity Right");
            break;
        default:
            internal_error("editor_window_set_food_properties invalid gravity");
            break;
        }
        // Update box position to the next box
        box_gravity.y1 += dy;
        box_gravity.y2 += dy;
    }
    // Update box position to cover all 5 subboxes
    box_gravity.y1 = gravity_y1;
    box_gravity.y2 = gravity_y2;

    blit_front(BufferMain, x1, y1, x2, y2);
    draw_mouse();

    get_left_mouse_click();
    while (true) {
        while (keypress_in_buffer()) {
            int c = get_keypress();
            if (c == KEY_ESC) {
                return;
            }
        }
        if (get_left_mouse_click()) {
            int mouse_x = 0, mouse_y = 0;
            get_mouse_position(&mouse_x, &mouse_y);
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
            if (is_in_box(mouse_x, mouse_y, box_cancel)) {
                return;
            }
            if (is_in_box(mouse_x, mouse_y, box_animation)) {
                erase_mouse();
                render_box(BufferMain, box_animation, ClickBoxPaletteId, DialogBorderPaletteId);
                Pabc2->write_centered(BufferMain, (box_animation.x1 + box_animation.x2) / 2, box_animation.y1 + 18,
                                      "-");
                blit_front(BufferMain, x1, y1, x2, y2);

                empty_keypress_buffer();
                while (true) {
                    int c = get_keypress();
                    if (c == KEY_ESC) {
                        break;
                    }
                    if (c >= '1' && c <= '9') {
                        *panimation = c - '1';
                        break;
                    }
                }
                draw_mouse();
                return; // TODO kind of weird that we return here but ok
            }
            if (is_in_box(mouse_x, mouse_y, box_gravity)) {
                int index = (mouse_y - box_gravity.y1) / dy;
                if (index >= list_box_height) {
                    index = list_box_height - 1;
                }
                LevelChanged = true;
                switch ((ObjectGravity)index) {
                case GRAVITY_NONE:
                    *pgravity = GRAVITY_NONE;
                    break;
                case GRAVITY_UP:
                    *pgravity = GRAVITY_UP;
                    break;
                case GRAVITY_DOWN:
                    *pgravity = GRAVITY_DOWN;
                    break;
                case GRAVITY_LEFT:
                    *pgravity = GRAVITY_LEFT;
                    break;
                case GRAVITY_RIGHT:
                    *pgravity = GRAVITY_RIGHT;
                    break;
                default:
                    internal_error("editor_window_set_food_properties invalid gravity");
                    break;
                }
                return; // TODO kind of weird that we return here but ok
            }
        }
        int mouse_x = 0, mouse_y = 0;
        get_mouse_position(&mouse_x, &mouse_y);
        if (mouse_x != MouseX && mouse_y != MouseY) {
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
        }
    }
}

void editor_window_level_properties() {
    invalidate_editor_gui_and_canvas();
    char foreground_name[10];
    char background_name[10];
    char levelname[71];
    strcpy(foreground_name, Ptop->foreground_name);
    strcpy(background_name, Ptop->background_name);
    strcpy(levelname, Ptop->levelname);
    char lgrname[20] = "";
    strcpy(lgrname, Ptop->lgrname);

    int x1 = 130;
    int y1 = 100;
    int x2 = 570;
    int y2 = 280;

    int okcancel_spacing = 10;
    int okcancel_width = 70;
    int x_middle = (x1 + x2) / 2;

    box box_ok = {x_middle - okcancel_spacing - okcancel_width, y2 - 30, x_middle - okcancel_spacing, y2 - 10};
    box box_cancel = {x_middle + okcancel_spacing, y2 - 30, x_middle + okcancel_spacing + okcancel_width, y2 - 10};

    int box_left = x1 + 100;
    box box_foreground = {box_left, y1 + 38, box_left + 80, y1 + 58};
    box box_background = {box_left, y1 + 60, box_left + 80, y1 + 80};
    box box_levelname = {box_left, y1 + 85, box_left + 320, y1 + 105};
    box box_lgr = {box_left, y1 + 110, box_left + 80, y1 + 130};

    get_left_mouse_click();
    bool rerender = true;
    while (true) {
        while (keypress_in_buffer()) {
            int c = get_keypress();
            if (c == KEY_ESC) {
                return;
            }
            if (c == KEY_ENTER) {
                if (strcmpi(Ptop->foreground_name, foreground_name) != 0 ||
                    strcmpi(Ptop->background_name, background_name) != 0 || strcmp(Ptop->levelname, levelname) != 0) {
                    LevelChanged = true;
                }
                strcpy(Ptop->foreground_name, foreground_name);
                strcpy(Ptop->background_name, background_name);
                strcpy(Ptop->levelname, levelname);
                if (strcmpi(lgrname, Ptop->lgrname) != 0) {
                    LevelChanged = true;
                    strcpy(Ptop->lgrname, lgrname);
                    load_lgr_file(Ptop->lgrname);
                    if (Ptop->discard_missing_lgr_assets(Plgr)) {
                        dialog_warn_lgr_assets_discarded();
                    }
                }
                return;
            }
        }
        if (get_left_mouse_click()) {
            int mouse_x = 0, mouse_y = 0;
            get_mouse_position(&mouse_x, &mouse_y);
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
            if (is_in_box(mouse_x, mouse_y, box_ok)) {
                if (strcmpi(Ptop->foreground_name, foreground_name) != 0 ||
                    strcmpi(Ptop->background_name, background_name) != 0 || strcmp(Ptop->levelname, levelname) != 0) {
                    LevelChanged = true;
                }
                strcpy(Ptop->foreground_name, foreground_name);
                strcpy(Ptop->background_name, background_name);
                strcpy(Ptop->levelname, levelname);
                if (strcmpi(lgrname, Ptop->lgrname) != 0) {
                    LevelChanged = true;
                    strcpy(Ptop->lgrname, lgrname);
                    load_lgr_file(Ptop->lgrname);
                    if (Ptop->discard_missing_lgr_assets(Plgr)) {
                        dialog_warn_lgr_assets_discarded();
                    }
                }
                return;
            }
            if (is_in_box(mouse_x, mouse_y, box_cancel)) {
                return;
            }
            if (is_in_box(mouse_x, mouse_y, box_foreground)) {
                char tmp[10] = "";
                editor_window_select_sprite_name(tmp, foreground_name, tmp, 2);
                erase_mouse();
                blit8(BufferMain, BufferBall);
                blit_front(BufferMain);
                draw_mouse();
                rerender = true;
            }
            if (is_in_box(mouse_x, mouse_y, box_background)) {
                char tmp[10] = "";
                editor_window_select_sprite_name(tmp, background_name, tmp, 2);
                erase_mouse();
                blit8(BufferMain, BufferBall);
                blit_front(BufferMain);
                draw_mouse();
                rerender = true;
            }
            if (is_in_box(mouse_x, mouse_y, box_levelname)) {
                editor_window_prompt_levelname(levelname);
                erase_mouse();
                blit8(BufferMain, BufferBall);
                blit_front(BufferMain);
                draw_mouse();
                rerender = true;
            }
            if (is_in_box(mouse_x, mouse_y, box_lgr)) {
                // TODO - I don't think we need to restore lgrname,
                // since the child function just doesn't update the value if cancelled
                char tmp[20] = "";
                strcpy(tmp, lgrname);
                if (!editor_window_choose_lgr(lgrname)) {
                    strcpy(lgrname, tmp);
                }
                erase_mouse();
                blit8(BufferMain, BufferBall);
                blit_front(BufferMain);
                draw_mouse();
                rerender = true;
            }
        }
        if (rerender) {
            rerender = false;
            erase_mouse();

            render_box(BufferMain, x1, y1, x2, y2, DialogPaletteId, DialogBorderPaletteId);
            Pabc2->write_centered(BufferMain, (x1 + x2) / 2, y1 + 22, "Level properties");

            render_box(BufferMain, box_ok, ButtonPaletteId, DialogBorderPaletteId);
            Pabc2->write_centered(BufferMain, (box_ok.x1 + box_ok.x2) / 2, box_ok.y1 + 15, "OK");
            render_box(BufferMain, box_cancel, ButtonPaletteId, DialogBorderPaletteId);
            Pabc2->write_centered(BufferMain, (box_cancel.x1 + box_cancel.x2) / 2, box_cancel.y1 + 15, "CANCEL");

            int write_left = x1 + 10;
            Pabc2->write(BufferMain, write_left, box_foreground.y1 + 15, "Foreground:");
            render_box(BufferMain, box_foreground, ClickBoxPaletteId, DialogBorderPaletteId);
            draw_textbox_left(BufferMain, box_foreground, ClickBoxPaletteId, foreground_name);
            Pabc2->write(BufferMain, write_left, box_background.y1 + 15, "Background:");
            render_box(BufferMain, box_background, ClickBoxPaletteId, DialogBorderPaletteId);
            draw_textbox_left(BufferMain, box_background, ClickBoxPaletteId, background_name);
            Pabc2->write(BufferMain, write_left, box_levelname.y1 + 15, "Level name:");
            render_box(BufferMain, box_levelname, ClickBoxPaletteId, DialogBorderPaletteId);
            draw_textbox_left(BufferMain, box_levelname, ClickBoxPaletteId, levelname);
            Pabc2->write(BufferMain, write_left, box_lgr.y1 + 15, "LGR file:");
            render_box(BufferMain, box_lgr, ClickBoxPaletteId, DialogBorderPaletteId);
            draw_textbox_left(BufferMain, box_lgr, ClickBoxPaletteId, lgrname);

            blit_front(BufferMain, x1, y1, x2, y2);
            draw_mouse();
        }
        int mouse_x = 0, mouse_y = 0;
        get_mouse_position(&mouse_x, &mouse_y);
        if (mouse_x != MouseX && mouse_y != MouseY) {
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
        }
    }
}

void editor_window_prompt_levelname(char* levelname) {
    char original_levelname[60];
    strcpy(original_levelname, levelname);

    erase_mouse();
    blit8(BufferBall, BufferMain);

    invalidate_editor_gui_and_canvas();

    int x1 = 50;
    int y1 = 200;
    int x2 = 600;
    int y2 = 280;

    empty_keypress_buffer();
    int i = 0;
    while (true) {
        BufferMain->fill_box(x1, y1, x2, y2, LevelNameDialogPaletteId);
        BufferMain->line(x1, y1, x2, y1, LevelNameDialogBorderPaletteId);
        BufferMain->line(x1, y2, x2, y2, LevelNameDialogBorderPaletteId);
        BufferMain->line(x1, y1, x1, y2, LevelNameDialogBorderPaletteId);
        BufferMain->line(x2, y1, x2, y2, LevelNameDialogBorderPaletteId);
        Pabc2->write_centered(BufferMain, (x2 + x1) / 2, 220,
                              "Type in the name of the level and the designer and press ENTER (ESC to cancel)!");
        int x = (x2 + x1) / 2 - Pabc1->len(levelname) / 2;
        Pabc2->write(BufferMain, x, 250, levelname);

        // Draw the _ under the current position
        char tmp[60];
        strcpy(tmp, levelname);
        tmp[i] = 0;
        Pabc2->write(BufferMain, x + Pabc1->len(tmp), 255, "-");

        blit_front(BufferMain, x1, y1, x2, y2);

        int c = get_keypress();
        if (c == KEY_ESC) {
            strcpy(levelname, original_levelname);
            draw_mouse();
            return;
        }
        if (c == KEY_ENTER) {
            if (levelname[0] == 0) {
                continue;
            }
            draw_mouse();
            return;
        }
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == ' ') {
            char tmp[60];
            sprintf(tmp, "Ext: %s", levelname);
            if (strlen(levelname) >= LEVELNAME_LENGTH || Pmenuabc->len(tmp) > 625) {
                continue;
            }
            int levelname_length = strlen(levelname);
            for (int j = levelname_length; j >= i; j--) {
                levelname[j + 1] = levelname[j];
            }
            levelname[i] = c;
            i++;
        }
        if (c == KEY_BACKSPACE) {
            if (levelname[0] == 0 || i <= 0) {
                continue;
            }
            int levelname_length = strlen(levelname);
            for (int j = i - 1; j < levelname_length; j++) {
                levelname[j] = levelname[j + 1];
            }
            i--;
        }
        if (c == KEY_DEL) {
            if (levelname[0] == 0 || i >= (signed int)strlen(levelname)) {
                continue;
            }
            int levelname_length = strlen(levelname);
            for (int j = i; j < levelname_length; j++) {
                levelname[j] = levelname[j + 1];
            }
        }
        if (c == KEY_LEFT && i > 0) {
            i--;
        }
        if (c == KEY_RIGHT && i < (signed int)strlen(levelname)) {
            i++;
        }
    }
}

void editor_window_view_options() {
    invalidate_editor_gui_and_canvas();

    int x1 = 200;
    int y1 = 100;
    int x2 = 360;
    int y2 = 230;
    int xtext = x1 + 14;
    box box_ok = {(x1 + x2) / 2 - 20, y2 - 30, (x1 + x2) / 2 + 20, y2 - 10};
    box box_polygons = {x1 + 110, y1 + 18, x1 + 140, y1 + 38};
    box box_grass = {x1 + 110, y1 + 40, x1 + 140, y1 + 60};
    box box_objects = {x1 + 110, y1 + 65, x1 + 140, y1 + 85};

    get_left_mouse_click();
    bool rerender = true;
    while (true) {
        while (keypress_in_buffer()) {
            int c = get_keypress();
            if (c == KEY_ESC || c == KEY_ENTER) {
                return;
            }
        }
        if (get_left_mouse_click()) {
            int mouse_x = 0, mouse_y = 0;
            get_mouse_position(&mouse_x, &mouse_y);
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
            if (is_in_box(mouse_x, mouse_y, box_ok)) {
                return;
            }
            if (is_in_box(mouse_x, mouse_y, box_polygons)) {
                DisplayPolygons = !DisplayPolygons;
                rerender = true;
            }
            if (is_in_box(mouse_x, mouse_y, box_grass)) {
                DisplayGrassPolygons = !DisplayGrassPolygons;
                rerender = true;
            }
            if (is_in_box(mouse_x, mouse_y, box_objects)) {
                DisplayObjects = !DisplayObjects;
                rerender = true;
            }
        }
        if (rerender) {
            rerender = false;
            erase_mouse();

            render_box(BufferMain, x1, y1, x2, y2, DialogPaletteId, DialogBorderPaletteId);

            render_box(BufferMain, box_ok, ButtonPaletteId, DialogBorderPaletteId);
            Pabc2->write_centered(BufferMain, (box_ok.x1 + box_ok.x2) / 2, box_ok.y1 + 15, "OK");

            Pabc2->write(BufferMain, xtext, box_polygons.y1 + 15, "View Polygons");
            render_box(BufferMain, box_polygons, ClickBoxPaletteId, DialogBorderPaletteId);
            if (DisplayPolygons) {
                draw_textbox_centered(BufferMain, box_polygons, ClickBoxPaletteId, "Yes", false);
            } else {
                draw_textbox_centered(BufferMain, box_polygons, ClickBoxPaletteId, "No", false);
            }
            Pabc2->write(BufferMain, xtext, box_grass.y1 + 15, "View Grass");
            render_box(BufferMain, box_grass, ClickBoxPaletteId, DialogBorderPaletteId);
            if (DisplayGrassPolygons) {
                draw_textbox_centered(BufferMain, box_grass, ClickBoxPaletteId, "Yes", false);
            } else {
                draw_textbox_centered(BufferMain, box_grass, ClickBoxPaletteId, "No", false);
            }
            Pabc2->write(BufferMain, xtext, box_objects.y1 + 15, "View Pictures");
            render_box(BufferMain, box_objects, ClickBoxPaletteId, DialogBorderPaletteId);
            if (DisplayObjects) {
                draw_textbox_centered(BufferMain, box_objects, ClickBoxPaletteId, "Yes", false);
            } else {
                draw_textbox_centered(BufferMain, box_objects, ClickBoxPaletteId, "No", false);
            }

            blit_front(BufferMain, x1, y1, x2, y2);
            draw_mouse();
        }
        int mouse_x = 0, mouse_y = 0;
        get_mouse_position(&mouse_x, &mouse_y);
        if (mouse_x != MouseX && mouse_y != MouseY) {
            erase_mouse();
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
        }
    }
}