#include "valaszt2.h"
#include "kozos.h"
#include "menukep.h"
#include "w_k.h"
#include "w_v.h"
#include "all.h"

// Interactive Menu with 2 Columns
navigator_entry* NavigatorEntries;                         // Left column
navigator_entry NavigatorEntries2[NAVIGATOR_ENTRIES2_MAX]; // Right column
int NavigatorEntriesMax = 1;
bool NavigatorCtrlAltPressed = false;

// Default menu placement
const int NAVIGATOR_DEFAULT_VISIBLE_ENTRIES = 11;
const int NAVIGATOR_DEFAULT_X1 = 200;
const int NAVIGATOR_DEFAULT_Y1 = 90;
const int NAVIGATOR_DEFAULT_DY = 33;

// Initialize the left column by counting the total number of files in our folders
void navigator_entries_init() {
    if (NavigatorEntries) {
        internal_error("navigator_entries_init already initialized!");
    }
    char filename[20];

    // Count level files
    int level_count = 0;
    bool finished = find_first("lev\\*.lev", filename);
    while (!finished) {
        level_count++;
        finished = find_next(filename);
    }
    find_close();

    int max_count = level_count;

    // Count replay files
    int replay_count = 0;
    finished = find_first("rec\\*.rec", filename);
    while (!finished) {
        replay_count++;
        finished = find_next(filename);
    }
    find_close();

    // Get max of two counts
    if (max_count < replay_count) {
        max_count = replay_count;
    }

    max_count += 220;
    if (max_count > NAVIGATOR_ENTRIES_MAX) {
        max_count = NAVIGATOR_ENTRIES_MAX;
    }

    NavigatorEntries = new navigator_entry[max_count + 10];
    if (!NavigatorEntries) {
        internal_error("navigator_entries_init out of memory!");
    }

    NavigatorEntriesMax = max_count;
    if (NavigatorEntriesMax < 200) {
        internal_error("navigator_entries_init max count invalid!");
    }
}

// Initialize a menu
navigator::navigator() {
    entries = nullptr;
    entries2 = nullptr;
    length = 0;
    enable_esc = false;
    max_visible_entries = 0;
    dy = 0;
    y1 = 0;
    x1 = 0;
    selected_index = 0;
    title[0] = 0;
    title_y = 30;
    pmenu = nullptr;
    return;
}

navigator::~navigator() {
    if (entries) {
        delete[] entries;
    }
    if (entries2) {
        delete[] entries2;
    }
    if (pmenu) {
        delete pmenu;
    }

    entries = nullptr;
    entries2 = nullptr;
    pmenu = nullptr;
    length = 0;
    enable_esc = false;
    max_visible_entries = 0;
    dy = 0;
    y1 = 0;
    x1 = 0;
    selected_index = 0;
}

// Load the menu with data from NavigatorEntries and NavigatorEntries2 (if two columns)
void navigator::setup(int length_p, bool two_columns_p) {
    if (entries) {
        internal_error("navigator::setup entries!");
    }
    length = length_p;
    two_columns = two_columns_p;
    if (length < 1 || length >= NavigatorEntriesMax) {
        internal_error("navigator::setup length too long!");
    }
    if (two_columns && length >= NAVIGATOR_ENTRIES2_MAX) {
        internal_error("navigator::setup length too long (two_columns)!");
    }
    entries = new navigator_entry[length];
    if (!entries) {
        internal_error("memory");
    }
    entries2 = nullptr;
    if (two_columns) {
        entries2 = new navigator_entry[length];
        if (!entries2) {
            internal_error("memory");
        }
    }
    for (int i = 0; i < length; i++) {
        if (strlen(NavigatorEntries[i]) > NAVIGATOR_ENTRY_TEXT_LENGTH) {
            internal_error("navigator::setup text length too long!:", NavigatorEntries[i]);
        }
        strcpy(entries[i], NavigatorEntries[i]);
        if (two_columns) {
            if (strlen(NavigatorEntries2[i]) > NAVIGATOR_ENTRY_TEXT_LENGTH) {
                internal_error("navigator::setup text length too long (two_columns)!:", NavigatorEntries2[i]);
            }
            strcpy(entries2[i], NavigatorEntries2[i]);
        }
    }
}

// Render and handle the menu
int navigator::navigate(text_line* extra_lines, int extra_lines_length, bool render_only) {
    if (length < 1 || max_visible_entries < 2) {
        internal_error("navigator::navigate invalid setup!");
    }

    // Make sure current selection isn't out of bounds
    if (selected_index > length - 1) {
        selected_index = length - 1;
    }

    // Center selection on the screen
    int view_index = selected_index - max_visible_entries / 2;
    int view_max = length - max_visible_entries;
    if (view_index > view_max) {
        view_index = view_max;
    }
    if (view_index < 0) {
        view_index = 0;
    }

    // Reset menu
    if (pmenu) {
        delete pmenu;
    }
    pmenu = new menu();

    // Loop
    empty_keypress_buffer();
    bool needs_rerender = true;
    NavigatorCtrlAltPressed = false;
    while (true) {
        // If we aren't only rendering, check keypresses
        if (!render_only) {
            while (true) {
                if (!keypress_in_buffer()) {
                    break;
                }
                int key = get_keypress();
                if (key == KEY_ESC) {
                    // Only if Esc allowed
                    if (enable_esc) {
                        return -1;
                    }
                } else if (key == KEY_ENTER) {
                    // Update to say if Ctrl+Alt was pressed
                    if (is_ctrl_alt_pressed()) {
                        NavigatorCtrlAltPressed = true;
                    }
                    return selected_index;
                } else if (key == KEY_UP) {
                    if (selected_index > 0) {
                        selected_index -= 1;
                        if (selected_index < view_index) {
                            view_index--;
                            needs_rerender = true;
                        }
                    }
                } else if (key == KEY_PGUP) {
                    if (selected_index > 0) {
                        selected_index -= max_visible_entries;
                        if (selected_index < 0) {
                            selected_index = 0;
                        }
                        if (selected_index < view_index) {
                            view_index = selected_index;
                            needs_rerender = true;
                        }
                    }
                } else if (key == KEY_DOWN) {
                    if (selected_index < length - 1) {
                        selected_index += 1;
                        if (selected_index > view_index + max_visible_entries - 1) {
                            view_index++;
                            needs_rerender = true;
                        }
                    }
                } else if (key == KEY_PGDOWN) {
                    if (selected_index < length - 1) {
                        selected_index += max_visible_entries;
                        if (selected_index >= length) {
                            selected_index = length - 1;
                        }
                        if (selected_index > view_index + max_visible_entries - 1) {
                            view_index = selected_index - max_visible_entries + 1;
                            needs_rerender = true;
                        }
                    }
                }
            }
        }

        // Render the screen
        if (needs_rerender) {
            needs_rerender = false;
            pmenu->clear();

            // Add extra text lines
            for (int i = 0; i < extra_lines_length; i++) {
                text_line* pline = &extra_lines[i];
                int center = strncmp(pline->text, CENTER_TEXT_PREFIX, sizeof(CENTER_TEXT_PREFIX) - 1);
                if (center == 0) {
                    pmenu->add_line_centered(&pline->text[sizeof(CENTER_TEXT_PREFIX) - 1], pline->x, pline->y);
                } else {
                    pmenu->add_line(pline->text, pline->x, pline->y);
                }
            }

            // Add Title
            pmenu->add_line_centered(title, SCREEN_WIDTH / 2, title_y);

            // Add the visible menu entries
            for (int i = 0; i < max_visible_entries; i++) {
                if (i >= length - view_index) {
                    break;
                }
                pmenu->add_line(entries[view_index + i], x1, y1 + i * dy);
            }

            // Add the second list if enabled
            if (two_columns) {
                for (int i = 0; i < max_visible_entries; i++) {
                    if (i >= length - view_index) {
                        break;
                    }
                    pmenu->add_line(entries2[view_index + i], x2, y1 + i * dy);
                }
            }
        }

        // Set helmet
        pmenu->set_helmet(x1 - 30, y1 + (selected_index - view_index) * dy);

        // Render
        pmenu->render();

        // Exit immediately if render only
        if (render_only) {
            return 0;
        }
    }
}

// Render only the menu entries, nothing else
void navigator::render() {
    if (!pmenu) {
        internal_error("navigator::render");
    }
    pmenu->render();
}