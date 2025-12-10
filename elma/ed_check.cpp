#include "ed_check.h"
#include "dialog.h"
#include "display.h"
#include "edituj.h"
#include "gyuru.h"
#include "topol.h"
#include "all.h"

// Topology Check

// Return true if topology error
bool check_topology(bool show_dialog) {
    dialog("Checking Topology, please wait!", DIALOG_BUTTONS, DIALOG_RETURN);

    // Enforce a minimum distance between all points in a polygon.
    // Randomly nudge them further apart
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        polygon* ppoly = Ptop->polygons[i];
        if (ppoly) {
            ppoly->fix_stacked_vertices();
        }
    }

    // Enforce a minimum angle for all vertices. Nudge them apart if needed
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        polygon* ppoly = Ptop->polygons[i];
        if (ppoly && !ppoly->is_grass) {
            ppoly->orientation_is_clockwise();
        }
    }

    // Artificially limit the maximum number of vertices because we are mean
    int vertex_count = 0;
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        polygon* ppoly = Ptop->polygons[i];
        if (ppoly) {
            vertex_count += ppoly->vertex_count;
        }
    }
    if (vertex_count > TOPOL_MAX_VERTICES) {
        if (show_dialog) {
            char tmp[100];
            sprintf(tmp, "There are %d vertices now in the level.", vertex_count);
            dialog("Error: The number of vertices must be less than " TOPOL_MAX_VERTICES_STRING "!", tmp,
                   "Please delete some vertices or polygons from this level!");
            invalidate_editor_gui_and_canvas();
            return true;
        } else {
            return true;
        }
    }

    // Check for intersecting lines
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        polygon* ppoly = Ptop->polygons[i];
        // Skip grass
        if (ppoly && !ppoly->is_grass) {
            for (int j = 0; j < ppoly->vertex_count; j++) {
                // Get the r, v of each line
                vect2 r = ppoly->vertices[j];
                vect2 v;
                if (j == ppoly->vertex_count - 1) {
                    v = ppoly->vertices[0] - r;
                } else {
                    v = ppoly->vertices[j + 1] - r;
                }
                // Check for intersection against every other line
                for (int k = 0; k < TOPOL_MAX_POLYGONS; k++) {
                    polygon* ppoly2 = Ptop->polygons[k];
                    if (ppoly2 && !ppoly2->is_grass) {
                        bool has_intersection = false;
                        vect2 intersection_point;
                        if (ppoly == ppoly2) {
                            // Comparing against its own polygon, prevent the line from being compared against itself
                            has_intersection = ppoly2->find_intersection_point(r, v, j, &intersection_point);
                        } else {
                            has_intersection = ppoly2->find_intersection_point(r, v, -1, &intersection_point);
                        }
                        if (has_intersection) {
                            if (show_dialog) {
                                zoom(intersection_point, 0.0000001);
                                dialog("Error: Two lines are intersecting each others!",
                                       "After this dialog you will see the intersection.",
                                       "Use Zoomout to see where it is located!");
                                invalidate_editor_gui_and_canvas();
                                return true;
                            } else {
                                return true;
                            }
                        }
                    }
                }
            }
        }
    }

    // Make sure objects are not outside of level borders
    double x1, y1, x2, y2;
    Ptop->get_min_max(&x1, &y1, &x2, &y2, false);
    x1 -= 1.0;
    y1 -= 1.0;
    x2 += 1.0;
    y2 += 1.0;
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        object* pobj = Ptop->objects[i];
        if (pobj) {
            if (pobj->r.x < x1 || pobj->r.x > x2 || pobj->r.y < y1 || pobj->r.y > y2) {
                if (show_dialog) {
                    zoom(pobj->r, 1.5);
                    dialog("Error: An object is outside the level borders!",
                           "After this dialog you will see the object.", "Use Zoomout to see where it is located!");
                    invalidate_editor_gui_and_canvas();
                    return true;
                } else {
                    return true;
                }
            }
        }
    }

    // Make sure start object isn't in the ground
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        object* pobj = Ptop->objects[i];
        if (pobj && pobj->type == TYPE_START) {
            if (!Ptop->is_sky(nullptr, &pobj->r)) {
                if (show_dialog) {
                    dialog("Error: The start object, which determines the place of the left wheel when you start to",
                           "play on a particular level, is inside ground!",
                           "If you cannot resolve this error message, you should try to move this object inside",
                           "ground, because it is possible that you have mixed up which is the ground and",
                           "which is the air.", "After this dialog you will see the object.",
                           "Use Zoomout to see where it is located!");
                    zoom(pobj->r, 1.5);
                }
                return true;
            }
        }
    }

    if (show_dialog) {
        dialog("Everything seems to be all right.");
    }
    return false;
}