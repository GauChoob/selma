#include "editplay.h"
#include "edittolt.h"
#include "edituj.h"
#include "lejatszo.h"
#include "load.h"
#include "recorder.h"
#include "state.h"
#include "topol.h"
#include "w_dd.h"
#include "w_k.h"
#include "all.h"

// Editor Play

void editor_play() {
    invalidate_editor_gui_and_canvas();
    if (LevelChanged || State->editor_filename[0] == 0 || Ptop->topology_errors) {
        if (!editor_save(false)) {
            return;
        }
    }

    if (Ptop->topology_errors) {
        return;
    }

    load_level_play(State->editor_filename);
    Prec1->erase(State->editor_filename);
    Prec2->erase(State->editor_filename);
    game_loop(State->editor_filename);

    empty_keypress_buffer();
    Peditorpal->set();
}
