#include "editmenu.h"
#include "dialog.h"
#include "display.h"
#include "edituj.h"
#include "topol.h"
#include "all.h"

// Editor Menu

bool editor_exit_dialog() {
    invalidate_editor_gui_and_canvas();
    if (LevelChanged) {
        if (dialog("There are unsaved changes in the level file.", "If you exit now, you will loose these changes.",
                   "Do you still want to exit?", DIALOG_BUTTONS, "Yes", "No") == 1) {
            return false;
        }
    }
    delete Ptop;
    Ptop = nullptr;
    return true;
}

void editor_zoom_out() {
    zoom_out();
    invalidate_editor_canvas();
}
