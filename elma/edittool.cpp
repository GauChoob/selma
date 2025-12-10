#include "edittool.h"
#include "d_pic.h"
#include "dialog.h"
#include "display.h"
#include "edittolt.h"
#include "edituj.h"
#include "gyuru.h"
#include "lgrfile.h"
#include "menukep.h"
#include "pic8.h"
#include "topol.h"
#include "w_v.h"
#include "all.h"

// Internal editor tool functions

// Top of screen helper text
void draw_tool_help() {
    switch (Tool) {
    case TOOL_MOVE:
        draw_tooltip("Move the cursor near a vertex or an object center you want to move, and click left button.");
        break;
    case TOOL_ZOOM_IN:
        draw_tooltip("Click the left button to place the first corner of zoom window.");
        break;
    case TOOL_CREATE_VERT:
        draw_tooltip("If you click left button near a vertex you will add to a polygon, else create a new polygon.");
        break;
    case TOOL_DELETE_VERT:
        draw_tooltip("Click the left button near the vertex you want to delete.");
        break;
    case TOOL_DELETE_POLY:
        draw_tooltip("Click the left button near any vertex of the polygon you want to delete.");
        break;
    case TOOL_CREATE_FOOD:
        draw_tooltip("Click the left button to place a new Food object.");
        break;
    case TOOL_CREATE_KILLER:
        draw_tooltip("Click the left button to place a new Killer object.");
        break;
    case TOOL_DELETE_OBJECT:
        draw_tooltip("Click the left button near the center of the object you want to delete.");
        break;
    case TOOL_CREATE_SPRITE:
        draw_tooltip("Click the left button to place a new Picture. Right button chooses picture.");
        break;
    case TOOL_DELETE_SPRITE:
        draw_tooltip("Click the left button near the left-up corner of the picture you want to delete. Right chooses.");
        break;
    default:
        draw_tooltip("draw_tool_help unknown tool!");
    }
}

static double MoveOriginalX = 0, MoveOriginalY = 0;

void tool_move_leftclick(int mouse_x, int mouse_y) {
    if (Ppoly || Pobj || Psp) {
        // We already are holding something in cursor, place it
        if ((Ppoly && Pobj) || (Ppoly && Psp) || (Pobj && Psp)) {
            internal_error("tool_move_leftclick (Ppoly && Pobj) || (Ppoly && Psp) || (Pobj && Psp)!");
        }
        if (Ppoly) {
            if (Pobj) {
                internal_error("tool_move_leftclick (Ppoly && Pobj)");
            }
            Ppoly->vertices[VertexIndex] = pixel_to_meter(mouse_x, mouse_y);
            Ppoly = nullptr;
        } else if (Pobj) {
            Pobj->r = pixel_to_meter(mouse_x, mouse_y);
            Pobj = nullptr;
        } else {
            Psp->r = pixel_to_meter(mouse_x, mouse_y);
            Psp = nullptr;
        }
        LevelChanged = true;
        draw_tool_help();
        invalidate_editor_canvas();
    } else {
        // We aren't holding anything. Grab the closest one within 10 pixels
        double x = pixel_to_meter_x(mouse_x);
        double y = pixel_to_meter_y(mouse_y);

        double distance_vertex, distance_object, distance_sprite;
        Ppoly = Ptop->get_closest_vertex(x, y, &VertexIndex, &distance_vertex);
        Pobj = Ptop->get_closest_object(x, y, &distance_object);
        Psp = Ptop->get_closest_sprite(x, y, &distance_sprite);
        if (!Ppoly && !Pobj && !Psp) {
            return;
        }
        if (Ppoly && Pobj) {
            if (distance_vertex < distance_object) {
                Pobj = nullptr;
            } else {
                Ppoly = nullptr;
            }
        }
        if (Ppoly && Psp) {
            if (distance_vertex < distance_sprite) {
                Psp = nullptr;
            } else {
                Ppoly = nullptr;
            }
        }
        if (Pobj && Psp) {
            if (distance_object < distance_sprite) {
                Psp = nullptr;
            } else {
                Pobj = nullptr;
            }
        }
        if ((Ppoly && Pobj) || (Ppoly && Psp) || (Pobj && Psp)) {
            internal_error("tool_move_leftclick", "(Ppoly && Pobj) || (Ppoly && Psp) || (Pobj && Psp)!");
        }
        if (Ppoly) {
            draw_tooltip("Move the vertex and press the left button to place it. Press ESC or right button to cancel.");
            MoveOriginalX = Ppoly->vertices[VertexIndex].x;
            MoveOriginalY = Ppoly->vertices[VertexIndex].y;
            mouse_x = meter_to_pixel_x(MoveOriginalX);
            mouse_y = meter_to_pixel_y(MoveOriginalY);
        } else if (Pobj) {
            draw_tooltip("Move the object and press the left button to place it. Press ESC or right button to cancel.");
            MoveOriginalX = Pobj->r.x;
            MoveOriginalY = Pobj->r.y;
            mouse_x = meter_to_pixel_x(MoveOriginalX);
            mouse_y = meter_to_pixel_y(MoveOriginalY);
        } else {
            draw_tooltip(
                "Move the picture and press the left button to place it. Press ESC or right button to cancel.");
            MoveOriginalX = Psp->r.x;
            MoveOriginalY = Psp->r.y;
            mouse_x = meter_to_pixel_x(MoveOriginalX);
            mouse_y = meter_to_pixel_y(MoveOriginalY);
        }
        set_mouse_position(mouse_x, mouse_y);
        erase_mouse();
        MouseX = mouse_x;
        MouseY = mouse_y;
        draw_mouse();
    }
}

void tool_move_rightclick(int mouse_x, int mouse_y) {
    if (Ppoly || Pobj || Psp) {
        // Drop what we are holding
        tool_move_esc();
        return;
    }

    // Otherwise, open the properties dialog for the closest sprite/polygon/object
    double distance_sprite = 0;
    double distance_vertex = 0;
    double distance_object = 0;

    double x = pixel_to_meter_x(mouse_x);
    double y = pixel_to_meter_y(mouse_y);

    sprite* psp = Ptop->get_closest_sprite(x, y, &distance_sprite);
    int vertex_index = 0;
    polygon* ppoly = Ptop->get_closest_vertex(x, y, &vertex_index, &distance_vertex);
    object* pobj = Ptop->get_closest_object(x, y, &distance_object);
    if (!psp && !ppoly && !pobj) {
        return;
    }
    if (psp && ppoly) {
        if (distance_sprite > distance_vertex) {
            psp = nullptr;
        } else {
            ppoly = nullptr;
        }
    }
    if (psp && pobj) {
        if (distance_sprite > distance_object) {
            psp = nullptr;
        } else {
            pobj = nullptr;
        }
    }
    if (ppoly && pobj) {
        if (distance_vertex > distance_object) {
            ppoly = nullptr;
        } else {
            pobj = nullptr;
        }
    }
    if ((ppoly && pobj) || (ppoly && psp) || (pobj && psp)) {
        // OBJDIFF: insignificant - two of these conditionals have a switched order
        internal_error("tool_move_rightclick ((ppoly && pobj) || (ppoly && psp) || (pobj && psp))");
    }
    if (psp) {
        editor_window_set_sprite_properties(psp);
    }
    if (ppoly) {
        editor_window_set_polygon_properties(ppoly);
    }
    if (pobj && pobj->type == TYPE_FOOD) {
        editor_window_set_food_properties("Select food subtype!", &pobj->gravity, &pobj->animation);
    }
}

void tool_move_esc() {
    // Drop what we are holding
    if (Ppoly) {
        Ppoly->vertices[VertexIndex].x = MoveOriginalX;
        Ppoly->vertices[VertexIndex].y = MoveOriginalY;
        Ppoly = nullptr;
        invalidate_editor_canvas();
    }
    if (Pobj) {
        Pobj->r.x = MoveOriginalX;
        Pobj->r.y = MoveOriginalY;
        Pobj = nullptr;
        invalidate_editor_canvas();
    }
    if (Psp) {
        Psp->r.x = MoveOriginalX;
        Psp->r.y = MoveOriginalY;
        Psp = nullptr;
        invalidate_editor_canvas();
    }
}

void tool_move_mousemove(int mouse_x, int mouse_y) {
    if (!Ppoly && !Pobj && !Psp) {
        internal_error("tool_move_mousemove !Pgy && !Pobj!");
    }
    if ((Ppoly && Pobj) || (Ppoly && Psp) || (Pobj && Psp)) {
        internal_error("tool_move_mousemove:", "(Ppoly && Pobj) || (Ppoly && Psp) || (Pobj && Psp)!");
    }

    erase_mouse();
    lock_frontbuffer_pic();

    // Update the position of the item by redrawing it at the old position to erase,
    // then drawing it at the new position
    if (Ppoly) {
        Ppoly->render_one_line(VertexIndex, VertexCreationDirectionPositive, false);
        Ppoly->render_one_line(VertexIndex, !VertexCreationDirectionPositive, false);
        double dx = pixel_to_meter_x(mouse_x);
        double dy = pixel_to_meter_y(mouse_y);
        Ppoly->update_vertex_position(VertexIndex, dx, dy);
        Ppoly->render_one_line(VertexIndex, VertexCreationDirectionPositive, false);
        Ppoly->render_one_line(VertexIndex, !VertexCreationDirectionPositive, false);
    } else if (Pobj) {
        Pobj->render();
        double dx = pixel_to_meter_x(mouse_x);
        double dy = pixel_to_meter_y(mouse_y);
        Pobj->r.x = dx;
        Pobj->r.y = dy;
        Pobj->render();
    } else {
        Psp->render();
        double dx = pixel_to_meter_x(mouse_x);
        double dy = pixel_to_meter_y(mouse_y);
        Psp->r.x = dx;
        Psp->r.y = dy;
        Psp->render();
    }

    unlock_frontbuffer_pic();
    MouseX = mouse_x;
    MouseY = mouse_y;
    draw_mouse();
}

bool NewTempPolygon = false;
static int NewTempPolygon_Vertex1X = 0, NewTempPolygon_Vertex1Y = 0;
static int NewTempPolygon_Vertex2X = 0, NewTempPolygon_Vertex2Y = 0;

void tool_create_vertex_leftclick(int mouse_x, int mouse_y) {
    LevelChanged = true;
    if (!Ppoly && !NewTempPolygon) {
        // We aren't holding anything, find the closest vertex
        double x = pixel_to_meter_x(mouse_x);
        double y = pixel_to_meter_y(mouse_y);

        Ppoly = Ptop->get_closest_vertex(x, y, &VertexIndex);
        if (!Ppoly) {
            // We didn't find a closest vertex. Create a new polygon
            int polygon_count = 0;
            for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
                if (Ptop->polygons[i]) {
                    polygon_count++;
                }
            }
            if (polygon_count >= TOPOL_MAX_POLYGONS) {
                dialog("You cannot create a new polygon",
                       "because you have already reached the maximum number of polygons (" TOPOL_MAX_POLYGONS_STRING
                       ")!");
                return;
            }
            draw_tooltip("Click the left button to place the second point. ESC or right button cancels.");
            // Temporarily store the first point in NewTempPolygon until we have at least two points, and then we
            // create a real new polygon
            NewTempPolygon = true;
            NewTempPolygon_Vertex1X = NewTempPolygon_Vertex2X = mouse_x;
            NewTempPolygon_Vertex1Y = NewTempPolygon_Vertex2Y = mouse_y;
            return;
        } else {
            // We found the closest vertex
            draw_tooltip("Click the left button to place point. SPACE and ENTER swaps. ESC or right button cancels.");
            erase_mouse();
            MouseX = meter_to_pixel_x(Ppoly->vertices[VertexIndex].x);
            MouseY = meter_to_pixel_y(Ppoly->vertices[VertexIndex].y);
            draw_mouse();
        }
    }

    // We are already holding a vertex
    if (Ppoly) {
        // Create a new vertex
        if (Ppoly->vertex_count >= POLYGON_MAX_VERTICES) {
            dialog("You cannot create a new vertex, because you have",
                   "already reached the maximum number of vertices in this polygon (" POLYGON_MAX_VERTICES_STRING ")!");
            return;
        }
        draw_tooltip("Click the left button to place point. SPACE and ENTER swaps. ESC or right button cancels.");
        Ppoly->insert_vertex(VertexIndex);
        invalidate_editor_canvas();
        if (VertexCreationDirectionPositive) {
            VertexIndex++;
        }
    } else {
        // We are creating a polygon and this is the second point, so there's no true polygon struct
        // Create an actual polygon struct now
        draw_tooltip("Click the left button to place point. SPACE and ENTER swaps. ESC or right button cancels.");
        if (!NewTempPolygon) {
            internal_error("tool_create_vertex_leftclick !NewTempPolygon !Ppoly");
        }
        for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
            if (!Ptop->polygons[i]) {
                Ppoly = Ptop->polygons[i] = new polygon;
                Ppoly->vertex_count = 3;
                Ppoly->vertices[0] = pixel_to_meter(NewTempPolygon_Vertex1X, NewTempPolygon_Vertex1Y);
                Ppoly->vertices[1] = pixel_to_meter(mouse_x, mouse_y);
                Ppoly->vertices[2] = pixel_to_meter(mouse_x, mouse_y);
                VertexIndex = 2;
                VertexCreationDirectionPositive = true;
                NewTempPolygon = false;
                invalidate_editor_canvas();
                return;
            }
        };
        internal_error("tool_create_vertex_leftclick no free polygon!");
    }
}

void tool_create_vertex_esc() {
    if (!Ppoly && !NewTempPolygon) {
        return;
    }

    draw_tool_help();
    if (Ppoly) {
        // If we have a polygon
        if (Ppoly->vertex_count <= 3) {
            // If we only have 3 points or less, delete the polygon
            int polygon_count = 0;
            for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
                if (Ptop->polygons[i]) {
                    polygon_count++;
                }
            }
            if (polygon_count <= 1) {
                internal_error("tool_create_vertex_esc polygon_count <= 1!");
            }

            bool found = false;
            for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
                if (Ptop->polygons[i] == Ppoly) {
                    found = true;
                    delete Ppoly;
                    Ppoly = nullptr;
                    Ptop->polygons[i] = nullptr;
                    VertexIndex = 0;
                    invalidate_editor_canvas();
                    break;
                }
            }
            if (!found) {
                internal_error("tool_create_vertex_esc !found!");
            }
        } else {
            // Delete the floating vertex
            Ppoly->delete_vertex(VertexIndex);
            Ppoly = nullptr;
            VertexIndex = 0;
            invalidate_editor_canvas();
        }
    } else {
        // Disable NewTempPolygon, our very first point representing a new polygon
        if (!NewTempPolygon) {
            internal_error("tool_create_vertex_esc !NewTempPolygon!");
        }
        NewTempPolygon = false;
        invalidate_editor_canvas();
    }
}

void tool_create_vertex_enter() {
    // Swap the direction of vertex creation
    VertexCreationDirectionPositive = !VertexCreationDirectionPositive;
    if (Ppoly && !NewTempPolygon) {
        invalidate_editor_canvas();
    }
}

void tool_create_vertex_space() {
    // Move the floating vertex over by 1 to a new place in the polygon
    if (!Ppoly || NewTempPolygon) {
        return;
    }
    int next_index = VertexIndex;
    if (VertexCreationDirectionPositive) {
        next_index--;
        if (next_index < 0) {
            next_index = Ppoly->vertex_count - 1;
        }
    } else {
        next_index++;
        if (next_index >= Ppoly->vertex_count) {
            next_index = 0;
        }
    }
    Ppoly->vertices[VertexIndex] = Ppoly->vertices[next_index];
    VertexIndex = next_index;
    MouseX = meter_to_pixel_x(Ppoly->vertices[VertexIndex].x);
    MouseY = meter_to_pixel_y(Ppoly->vertices[VertexIndex].y);
    set_mouse_position(MouseX, MouseY);
    VertexCreationDirectionPositive = !VertexCreationDirectionPositive;
    invalidate_editor_canvas();
}

void tool_create_vertex_mousemove(int mouse_x, int mouse_y) {
    if (!Ppoly && !NewTempPolygon) {
        internal_error("tool_create_vertex_mousemove invalid call!");
    }
    erase_mouse();
    lock_frontbuffer_pic();
    // Erase existing line by drawing over it, then draw new line
    if (Ppoly) {
        Ppoly->render_one_line(VertexIndex, VertexCreationDirectionPositive, true);
        Ppoly->render_one_line(VertexIndex, !VertexCreationDirectionPositive, false);
        double dx = pixel_to_meter_x(mouse_x);
        double dy = pixel_to_meter_y(mouse_y);
        Ppoly->update_vertex_position(VertexIndex, dx, dy);
        Ppoly->render_one_line(VertexIndex, VertexCreationDirectionPositive, true);
        Ppoly->render_one_line(VertexIndex, !VertexCreationDirectionPositive, false);
        MouseX = mouse_x;
        MouseY = mouse_y;
    } else {
        if (!NewTempPolygon) {
            internal_error("tool_create_vertex_mousemove !NewTempPolygon");
        }
        render_line(pixel_to_meter(NewTempPolygon_Vertex1X, NewTempPolygon_Vertex1Y),
                    pixel_to_meter(NewTempPolygon_Vertex2X, NewTempPolygon_Vertex2Y), false);
        MouseX = NewTempPolygon_Vertex2X = mouse_x;
        MouseY = NewTempPolygon_Vertex2Y = mouse_y;
        render_line(pixel_to_meter(NewTempPolygon_Vertex1X, NewTempPolygon_Vertex1Y),
                    pixel_to_meter(NewTempPolygon_Vertex2X, NewTempPolygon_Vertex2Y), false);
    }
    unlock_frontbuffer_pic();
    draw_mouse();
}

void tool_delete_vertex_leftclick(int mouse_x, int mouse_y) {
    if (Ppoly) {
        internal_error("tool_delete_vertex_leftclick Ppoly");
    }
    double x = pixel_to_meter_x(mouse_x);
    double y = pixel_to_meter_y(mouse_y);

    int vertex_index = 0;
    polygon* ppoly = Ptop->get_closest_vertex(x, y, &vertex_index);
    if (!ppoly) {
        return;
    }
    if (ppoly->vertex_count < 3) {
        internal_error("tool_delete_vertex_leftclick ppoly->vertex_count < 3");
    }
    if (ppoly->vertex_count == 3) {
        // TODO call delete polygon here instead of throwing dialog?
        dialog("You cannot delete this vertex, because every polygon must",
               "have at least three vertices! If you want to delete the",
               "whole polygon, please select the DEL POLYGON tool!");
        return;
    }
    ppoly->delete_vertex(vertex_index);
    LevelChanged = true;
    invalidate_editor_canvas();
}

void tool_delete_polygon_leftclick(int mouse_x, int mouse_y) {
    if (Ppoly) {
        internal_error("tool_delete_polygon_leftclick Ppoly");
    }
    double x = pixel_to_meter_x(mouse_x);
    double y = pixel_to_meter_y(mouse_y);

    int vertex_index = 0;
    polygon* ppoly = Ptop->get_closest_vertex(x, y, &vertex_index);
    if (!ppoly) {
        return;
    }
    int polygon_count = 0;
    int i;
    for (i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        if (Ptop->polygons[i]) {
            polygon_count++;
        }
    }
    if (polygon_count == 0) {
        internal_error("tool_delete_polygon_leftclick no polys");
    }
    if (polygon_count == 1) {
        dialog("This is the only polygon, so you cannot delete it.");
        return;
    }
    for (i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        if (Ptop->polygons[i] == ppoly) {
            delete Ptop->polygons[i];
            Ptop->polygons[i] = nullptr;
            LevelChanged = true;
            invalidate_editor_canvas();
            return;
        }
    }
    internal_error("tool_delete_polygon_leftclick poly not found");
}

// TODO currently selected food type when you Create Food, but there's no way to change it
ObjectGravity DefaultGravity = GRAVITY_NONE;
int DefaultAnimation = 0;

// TODO instead of food, we could have the object type to create Killer/Flower/Exits
void tool_create_object_leftclick(int mouse_x, int mouse_y, int food) {
    int object_count = 0;
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        if (Ptop->objects[i]) {
            object_count++;
        }
    }
    if (object_count >= TOPOL_MAX_OBJECTS) {
        dialog("You have already reached the maximum number of objects (" TOPOL_MAX_OBJECTS_MINUS_TWO_STRING ")!");
        return;
    }
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        if (!Ptop->objects[i]) {
            double x = pixel_to_meter_x(mouse_x);
            double y = pixel_to_meter_y(mouse_y);
            ObjectType object_type = TYPE_FOOD;
            if (!food) {
                object_type = TYPE_KILLER;
            }
            Ptop->objects[i] = new object(x, y, object_type);
            if (food) {
                Ptop->objects[i]->gravity = DefaultGravity;
                Ptop->objects[i]->animation = DefaultAnimation;
            }
            invalidate_editor_canvas();
            LevelChanged = true;
            return;
        }
    }
    internal_error("tool_create_object_leftclick no free object slot!");
}

void tool_delete_object_leftclick(int mouse_x, int mouse_y) {
    double x = pixel_to_meter_x(mouse_x);
    double y = pixel_to_meter_y(mouse_y);
    object* pobj = Ptop->get_closest_object(x, y);
    if (!pobj) {
        return;
    }
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        if (Ptop->objects[i] == pobj) {
            if (pobj->type == TYPE_EXIT) {
                dialog("You cannot delete the Exit object!");
                return;
            }
            if (pobj->type == TYPE_START) {
                dialog("You cannot delete the Start object!");
                return;
            }
            delete pobj;
            Ptop->objects[i] = nullptr;
            LevelChanged = true;
            invalidate_editor_canvas();
            return;
        }
    }
    internal_error("tool_delete_object_leftclick obj not found");
}

bool ZoomInTopLeft = false; // true if first click on Zoom In occurred
static int Zoomx1 = 0, Zoomy1 = 0;
static int Zoomx2 = 0, Zoomy2 = 0;

void tool_zoom_in_leftclick(int mouse_x, int mouse_y) {
    if (ZoomInTopLeft) {
        // Second click
        draw_tool_help();
        zoom_in(Zoomx1, Zoomy1, mouse_x, mouse_y);
        ZoomInTopLeft = false;
        invalidate_editor_canvas();
    } else {
        // First click
        draw_tooltip("Click left button to place the second corner of zoom window. ESC or right button cancels.");
        ZoomInTopLeft = true;
        Zoomx1 = Zoomx2 = mouse_x;
        Zoomy1 = Zoomy2 = mouse_y;
    }
}

void tool_zoom_in_esc() {
    if (ZoomInTopLeft) {
        draw_tool_help();
        ZoomInTopLeft = false;
        invalidate_editor_canvas();
    }
}

// Draw a single pixel in the editor to draw the zoom in box
static void draw_zoom_in_rectangle_pixel(int x, int y) {
    unsigned char palette_id = BufferMain->gpixel(x, y);
    palette_id += 128;
    BufferMain->ppixel(x, y, palette_id);
    ppixel_front(x, y, palette_id);
}

// Draw the zoom in rectangle
static void draw_zoom_in_rectangle(int x1, int y1, int x2, int y2) {
    if (x2 < x1) {
        int tmp = x1;
        x1 = x2;
        x2 = tmp;
    }
    if (y2 < y1) {
        int tmp = y1;
        y1 = y2;
        y2 = tmp;
    }
    for (int x = x1; x <= x2; x++) {
        draw_zoom_in_rectangle_pixel(x, y1);
        draw_zoom_in_rectangle_pixel(x, y2);
    }
    for (int y = y1; y <= y2; y++) {
        draw_zoom_in_rectangle_pixel(x1, y);
        draw_zoom_in_rectangle_pixel(x2, y);
    }
}

void tool_zoom_in_mousemove(int mouse_x, int mouse_y) {
    erase_mouse();
    if (ZoomInTopLeft) {
        // One click, so erase the old box and draw the new zoom in box
        lock_frontbuffer_pic();
        draw_zoom_in_rectangle(Zoomx1, Zoomy1, Zoomx2, Zoomy2);
        Zoomx2 = mouse_x;
        Zoomy2 = mouse_y;
        MouseX = mouse_x;
        MouseY = mouse_y;
        draw_zoom_in_rectangle(Zoomx1, Zoomy1, Zoomx2, Zoomy2);
        unlock_frontbuffer_pic();
    } else {
        MouseX = mouse_x;
        MouseY = mouse_y;
    }
    draw_mouse();
}

void tool_create_sprite_rightclick() {
    if (!Plgr) {
        internal_error("tool_create_sprite_rightclick !Plgr");
    }
    if (Plgr->picture_count <= 0) {
        dialog("There are not any pictures in the LGR file!");
        return;
    }
    editor_window_choose_sprite();
}

void tool_create_sprite_leftclick(int mouse_x, int mouse_y) {
    if (!Plgr) {
        internal_error("tool_create_sprite_leftclick !Plgr");
    }
    if (Plgr->picture_count <= 0) {
        dialog("There are not any pictures in the LGR file!");
        return;
    }

    int sprite_count = 0;
    for (int i = 0; i < TOPOL_MAX_SPRITES; i++) {
        if (Ptop->sprites[i]) {
            sprite_count++;
        }
    }
    if (sprite_count >= TOPOL_MAX_SPRITES) {
        dialog("You have already reached the maximum number of pictures (" TOPOL_MAX_SPRITES_STRING ")!");
        return;
    }
    if (Plgr->selected_picture_name[0] || (Plgr->selected_texture_name[0] && Plgr->selected_mask_name[0])) {
        for (int i = 0; i < TOPOL_MAX_SPRITES; i++) {
            if (!Ptop->sprites[i]) {
                double x = pixel_to_meter_x(mouse_x);
                double y = pixel_to_meter_y(mouse_y);
                Ptop->sprites[i] = new sprite(x, y, Plgr->selected_picture_name, Plgr->selected_texture_name,
                                              Plgr->selected_mask_name);
                invalidate_editor_canvas();
                LevelChanged = true;
                return;
            }
        }
        internal_error("tool_create_sprite_leftclick no free sprite slot!");
    }
}

// Delete sprite left click
void tool_delete_sprite_leftclick(int mouse_x, int mouse_y) {
    double x = pixel_to_meter_x(mouse_x);
    double y = pixel_to_meter_y(mouse_y);
    sprite* psp = Ptop->get_closest_sprite(x, y);
    if (!psp) {
        return;
    }
    for (int i = 0; i < TOPOL_MAX_SPRITES; i++) {
        if (Ptop->sprites[i] == psp) {
            delete psp;
            Ptop->sprites[i] = nullptr;
            LevelChanged = true;
            invalidate_editor_canvas();
            return;
        }
    }
    internal_error("tool_delete_sprite_leftclick sprite not found");
}