#pragma once

class menu;
struct text_line;

#define NAVIGATOR_ENTRY_TEXT_LENGTH 40
#define NAVIGATOR_ENTRIES_MAX 40000
#define NAVIGATOR_ENTRIES2_MAX 110

#define CENTER_TEXT_PREFIX "*$$^&|@"

typedef char navigator_entry[NAVIGATOR_ENTRY_TEXT_LENGTH + 2];

extern navigator_entry* NavigatorEntries;
extern navigator_entry NavigatorEntries2[NAVIGATOR_ENTRIES2_MAX];

extern int NavigatorEntriesMax;
extern bool NavigatorCtrlAltPressed;

extern const int NAVIGATOR_DEFAULT_VISIBLE_ENTRIES;
extern const int NAVIGATOR_DEFAULT_X1;
extern const int NAVIGATOR_DEFAULT_Y1;
extern const int NAVIGATOR_DEFAULT_DY;

void navigator_entries_init();

class navigator {
  public:
    navigator_entry* entries;  // First list max ~40000
    navigator_entry* entries2; // Second list max 110
    int length;                // Length of the entries
    bool two_columns;          // if entries2 is used
    menu* pmenu;               // menu instance used to draw menu
    int selected_index;        // index of currently selected row
    int x1;                    // X of entries
    int y1;                    // Y of top list entry
    int dy;                    // Delta Y between each entry
    int max_visible_entries;   // Max number of entries to display at once
    int x2;                    // X of entries2, if it exists
    int title_y;               // Y of Title (X is centered)
    bool enable_esc;           // If 1 esc is a valid button
    char title[100];           // Title to render

    navigator();
    ~navigator();
    void setup(int length_p, bool two_columns_p);
    int navigate(text_line* extra_lines = nullptr, int extra_lines_length = 0, bool render_only = false);
    void render();
};
