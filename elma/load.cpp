#include "load.h"
#include "adatok.h"
#include "dialog.h"
#include "ecset.h"
#include "edituj.h"
#include "lgrfile.h"
#include "menukep.h"
#include "szakasz.h"
#include "topol.h"
#include "w_k.h"
#include "w_v.h"
#include "all.h"

bool LevelSaved = false; // Level has been saved in editor, so possibly changed
char CurrentLevelName[20];

// Load for play
bool load_level_play(const char* levelname) {
    if (!levelname) {
        internal_error("load_level_play !levelname!");
    }
    if (strlen(levelname) > 12 || !levelname[0]) {
        internal_error("load_level_play strlen( levelname ) > 12 || !levelname[0]!: ", levelname);
    }

    if (LevelSaved || !Ptop || !Plines || strcmpi(levelname, CurrentLevelName) != 0) {
        LevelSaved = false;
        strcpy(CurrentLevelName, levelname);
        if (Ptop) {
            delete Ptop;
        }
        Ptop = new topol(levelname);

        if (Ptop->topology_errors) {
            menu men;
            men.add_line_centered("Level file has some topology errors!", SCREEN_WIDTH / 2, 190);
            men.add_line_centered("Use the editor to fix them!", SCREEN_WIDTH / 2, 240);
            empty_keypress_buffer();
            while (true) {
                if (keypress_in_buffer()) {
                    int c = get_keypress();
                    if (c == KEY_ESC || c == KEY_ENTER) {
                        delete Ptop;
                        Ptop = nullptr;
                        return false;
                    }
                }
                men.render();
            }
        }

        // Check for missing lgr assets and delete them
        load_lgr_file(Ptop->lgrname);
        Ptop->discard_missing_lgr_assets(Plgr);

        delete Plines;
        Plines = new lines(Ptop);
        if (HeadRadius > Pmot1->left_wheel.radius) {
            Plines->setup(HeadRadius);
        } else {
            Plines->setup(Pmot1->left_wheel.radius);
        }

        create_canvases();
    }
    return true;
}

// Load for editor
bool load_level_editor(const char* levelname, bool force_reload) {
    bool locked = false;
    if (!levelname) {
        internal_error("load_level_editor !levelname!");
    }
    if (strlen(levelname) > 12 || !levelname[0]) {
        internal_error("load_level_editor strlen( levelname ) > 12 || !levelname[0]!: ", levelname);
    }

    if (force_reload || LevelSaved || !Ptop || Ptop->locked || strcmpi(levelname, CurrentLevelName) != 0) {
        LevelSaved = false;
        strcpy(CurrentLevelName, levelname);
        if (Ptop) {
            delete Ptop;
        }

        if (strcmpi(levelname, DEFAULT_LEVEL_NAME) == 0) {
            Ptop = new topol();
            CurrentLevelName[0] = 0;
        } else {
            Ptop = new topol(levelname);
        }

        if (Ptop->locked) {
            locked = true;
            char tmp[80];
            sprintf(tmp, "The file '%s' is locked, you cannot edit it!", levelname);
            dialog(tmp);
            delete Ptop;
            Ptop = new topol();
        }

        // Check for missing lgr assets and delete them
        load_lgr_file(Ptop->lgrname);
        if (Ptop->discard_missing_lgr_assets(Plgr)) {
            dialog_warn_lgr_assets_discarded();
        }
    }

    delete Plines;
    Plines = nullptr;

    if (Ptop->toptens.single.timecount > 0 || Ptop->toptens.multi.timecount > 0) {
        dialog("Warning!", "The level file you are opening has some best times.",
               "If you save this level file, these times will be erased!");
    }
    return !locked;
}

// Delete the level
void invalidate_ptop() {
    if (Ptop) {
        delete Ptop;
        Ptop = nullptr;
    }
}

void dialog_warn_lgr_assets_discarded() {
    dialog("The LGR file has changed since the last edition of this level and",
           "some parts (pictures, textures or border polygons) of the level", "must have been deleted!", "",
           "!!!!IMPORTANT!!!!", "If you do not want to loose these parts, do not save this level",
           "on its original name!");
}