#include "utkozes2.h"
#include "adatok.h"
#include "ecset.h"
#include "edituj.h"
#include "lejatszo.h"
#include "topol.h"
#include "vekt2.h"
#include "w_v.h"
#include "all.h"

// Collision 2

// Find the first object that the specified wheel/head touches and return the index
int collect_object(vect2 r, double radius) {
    if (!Pcanvas_background) {
        internal_error("collect_object missing canvas");
    }

    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        object* pobj = Ptop->objects[i];
        if (!pobj) {
            return -1;
        }
        if (!pobj->active) {
            continue;
        }
        if (pobj->type == TYPE_EXIT && (!Single && FlagTag)) {
            continue;
        }
        vect2 diff = r - pobj->r;
        double max_distance = ObjectRadius + radius;
        if (diff.x * diff.x + diff.y * diff.y < max_distance * max_distance) {
            return i;
        }
    }
    return -1;
}
