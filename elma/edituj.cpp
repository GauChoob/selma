#include "edituj.h"
#include "abc8.h"
#include "d_pic.h"
#include "dialog.h"
#include "display.h"
#include "ed_check.h"
#include "edithelp.h"
#include "editmenu.h"
#include "editplay.h"
#include "edittolt.h"
#include "edittool.h"
#include "gyuru.h"
#include "lgrfile.h"
#include "load.h"
#include "menukep.h"
#include "pic8.h"
#include "topol.h"
#include "w_dd.h"
#include "w_k.h"
#include "w_v.h"
#include "all.h"

// Internal Editor New (main file)

unsigned char MenuBorderPaletteId = 0, MenuPaletteId = 1, MenuSelectedToolPaletteId = 2, BackgroundPaletteId = 3,
              ClickBoxPaletteId = 9;

topol* Ptop = nullptr;

abc8 *Pabc1 = nullptr, *Pabc2 = nullptr;

polygon* Ppoly = nullptr;
int VertexIndex = 0;
bool VertexCreationDirectionPositive = false;

object* Pobj = nullptr;

sprite* Psp = nullptr;

bool LevelChanged = false;

// Count the number of completed levels, excluding skipped
static int completed_levels() {
    int player_index = get_player_index(State->player1);
    player* pplayer = &State->players[player_index];
    int skip_count = 0;
    for (int i = 0; i < pplayer->levels_completed; i++) {
        if (pplayer->skipped[i]) {
            skip_count++;
        }
    }
    return pplayer->levels_completed - skip_count;
}

ddpal* Peditorpal;
static unsigned char Peditorpal_raw[256 * 3];

// Create the editor palette
void create_editor_palette() {
    memset(Peditorpal_raw, 128, sizeof(Peditorpal_raw));
    // MenuBorderPaletteId / DialogBorderPaletteId
    Peditorpal_raw[3 * 0 + 0] = 0;
    Peditorpal_raw[3 * 0 + 1] = 0;
    Peditorpal_raw[3 * 0 + 2] = 0;
    // MenuPaletteId
    Peditorpal_raw[3 * 1 + 0] = 122;
    Peditorpal_raw[3 * 1 + 1] = 131;
    Peditorpal_raw[3 * 1 + 2] = 181;
    // MenuSelectedToolPaletteId
    Peditorpal_raw[3 * 2 + 0] = 48;
    Peditorpal_raw[3 * 2 + 1] = 56;
    Peditorpal_raw[3 * 2 + 2] = 107;
    // BackgroundPaletteId
    Peditorpal_raw[3 * 3 + 0] = 171;
    Peditorpal_raw[3 * 3 + 1] = 146;
    Peditorpal_raw[3 * 3 + 2] = 142;
    // DialogPaletteId / LevelNameDialogPaletteId
    Peditorpal_raw[3 * 4 + 0] = 252;
    Peditorpal_raw[3 * 4 + 1] = 218;
    Peditorpal_raw[3 * 4 + 2] = 213;
    // LevelNameDialogBorderPaletteId
    Peditorpal_raw[3 * 5 + 0] = 0;
    Peditorpal_raw[3 * 5 + 1] = 0;
    Peditorpal_raw[3 * 5 + 2] = 0;
    // EditorListPaletteId
    Peditorpal_raw[3 * 6 + 0] = 213;
    Peditorpal_raw[3 * 6 + 1] = 148;
    Peditorpal_raw[3 * 6 + 2] = 139;
    // EditorListSelectedPaletteId
    Peditorpal_raw[3 * 7 + 0] = 223;
    Peditorpal_raw[3 * 7 + 1] = 209;
    Peditorpal_raw[3 * 7 + 2] = 206;
    // ButtonPaletteId
    Peditorpal_raw[3 * 8 + 0] = 198;
    Peditorpal_raw[3 * 8 + 1] = 202;
    Peditorpal_raw[3 * 8 + 2] = 231;
    // ClickBoxPaletteId
    Peditorpal_raw[3 * 9 + 0] = 255;
    Peditorpal_raw[3 * 9 + 1] = 255;
    Peditorpal_raw[3 * 9 + 2] = 255;
    // Unused
    Peditorpal_raw[3 * 10 + 0] = 180;
    Peditorpal_raw[3 * 10 + 1] = 120;
    Peditorpal_raw[3 * 10 + 2] = 110;
    // Unused
    Peditorpal_raw[3 * 39 + 0] = 0;
    Peditorpal_raw[3 * 39 + 1] = 0;
    Peditorpal_raw[3 * 39 + 2] = 0;
    // Unused
    Peditorpal_raw[3 * 59 + 0] = 0;
    Peditorpal_raw[3 * 59 + 1] = 0;
    Peditorpal_raw[3 * 59 + 2] = 0;
    // Unused
    Peditorpal_raw[3 * 62 + 0] = 255;
    Peditorpal_raw[3 * 62 + 1] = 255;
    Peditorpal_raw[3 * 62 + 2] = 255;

    // True color RGB222 (i == 0x00RRGGBB)
    for (int i = 0; i < 64; i++) {
        int r = (i >> 4);
        int g = (i >> 2) & 3;
        int b = (i >> 0) & 3;
        Peditorpal_raw[3 * (i + 64) + 0] = r * 64 + 8;
        Peditorpal_raw[3 * (i + 64) + 1] = g * 64 + 8;
        Peditorpal_raw[3 * (i + 64) + 2] = b * 64 + 8;
    }
    // 128-255 is the inverse color when mousing over or drawing over
    // OBJDIFF: minor - insignificant re-ordering
    for (int i = 0; i < 128; i++) {
        int i2 = 3 * (i + 128);
        int i1 = 3 * i;
        int sum = Peditorpal_raw[i1 + 0];
        sum += Peditorpal_raw[i1 + 1];
        sum += Peditorpal_raw[i1 + 2];
        if (sum >= 128 * 3) {
            Peditorpal_raw[1 * i2 + 2] = 0;
            Peditorpal_raw[1 * i2 + 1] = 0;
            Peditorpal_raw[1 * i2 + 0] = 0;
        } else {
            Peditorpal_raw[1 * i2 + 2] = 255;
            Peditorpal_raw[1 * i2 + 1] = 255;
            Peditorpal_raw[1 * i2 + 0] = 255;
        }
    }
    // Divide all palettes by 4 due to DOS-era stuff
    for (int i = 0; i < 256 * 3; i++) {
        Peditorpal_raw[i] /= 4;
    }
    if (Peditorpal) {
        internal_error("create_editor_palette twice!");
    }
    Peditorpal = new ddpal(Peditorpal_raw);
}

static bool MouseDrawn = false;
static bool MouseShapeX = false;

int MouseX = 0, MouseY = 0;

// Flip the pixel value to draw the mouse
static void draw_mouse_pixel(int x, int y) {
    if (x < 0 || y < 0 || x > SCREEN_WIDTH - 1 || y > SCREEN_HEIGHT - 1) {
        return;
    }
    unsigned char palette_id = BufferMain->gpixel(x, y);
    palette_id += 128;
    BufferMain->ppixel(x, y, palette_id);
    ppixel_front(x, y, palette_id);
}

// Draw the mouse as an X if MouseShapeX, or else as a +
static void draw_mouse_cursor() {
    int radius = 4;
    lock_frontbuffer_pic();
    for (int i = -radius; i <= radius; i++) {
        if (MouseShapeX) {
            draw_mouse_pixel(MouseX + i, MouseY + i);
            if (i != 0) {
                draw_mouse_pixel(MouseX + i, MouseY - i);
            }
        } else {
            draw_mouse_pixel(MouseX + i, MouseY);
            if (i != 0) {
                draw_mouse_pixel(MouseX, MouseY + i);
            }
        }
    }
    unlock_frontbuffer_pic();
}

// Erase the mouse
void erase_mouse() {
    if (!MouseDrawn) {
        internal_error("erase_mouse !MouseDrawn!");
    }
    MouseDrawn = false;
    draw_mouse_cursor();
}

// Draw the mouse
void draw_mouse() {
    if (MouseDrawn) {
        internal_error("draw_mouse MouseDrawn!");
    }
    MouseDrawn = true;
    draw_mouse_cursor();
}

static char ToolHelpText[110] = "";

// Draw the help text at the top of the editor
void draw_tooltip(const char* text) {
    if (text) {
        if (strlen(text) > 100) {
            internal_error("draw_tooltip strlen( text ) > 100!", text);
        }
        strcpy(ToolHelpText, text);
    }
    int x1 = 1, y1 = 18, x2 = 638, y2 = EditorMenuY - 2;
    BufferMain->fill_box(x1, y1, x2, y2, BackgroundPaletteId);
    Pabc1->write(BufferMain, 10, y1 + 12, ToolHelpText);
    blit_front(BufferMain, x1, y1, x2, y2);
}

static bool RedrawEditorCanvas = false;
// Redraw the internal editor bottom-right view
void invalidate_editor_canvas() { RedrawEditorCanvas = true; }

static bool RedrawEntireEditor = false;
// Redraw the entire internal editor
void invalidate_editor_gui_and_canvas() { RedrawEntireEditor = true; }

static const int CommandsLength = 13, ToolsLength = 10;
static const int MenuLength = CommandsLength + ToolsLength, EditorMenuDy = 19;

static char MenuText[23][15] = {"Exit",
                                "New",
                                "Open",
                                "Save As",
                                "Save",
                                "Save and Play",
                                "Check Topology",
                                "Properties",
                                "Zoom Out",
                                "Zoom Fill",
                                "View Options",
                                "Help",
                                "",
                                "Move",
                                "Zoom In",
                                "Create Vertex",
                                "Delete Vertex",
                                "Delete Polygon",
                                "Create Food",
                                "Create Killer",
                                "Delete Object",
                                "Create Picture",
                                "Delete Picture"};

ToolType Tool = TOOL_MOVE;

static char TooltipPictureName[10];
static char TooltipTextureName[10];
static char TooltipMaskName[10];
static pic8* TooltipBuffer; // Temp picture to picture tooltip to top of editor

// Show selected picture tooltip
void draw_sprite_tooltip(const char* picturename, const char* texturename, const char* maskname, int distance,
                         LgrClipping clipping) {
    if (strcmp(picturename, TooltipPictureName) == 0 && strcmp(texturename, TooltipTextureName) == 0 &&
        strcmp(maskname, TooltipMaskName) == 0) {
        return;
    }
    strcpy(TooltipPictureName, picturename);
    strcpy(TooltipTextureName, texturename);
    strcpy(TooltipMaskName, maskname);
    if (!TooltipBuffer) {
        TooltipBuffer = new pic8(400, 17);
    }
    TooltipBuffer->fill_box(BackgroundPaletteId);
    if (picturename[0] && (texturename[0] || maskname[0])) {
        internal_error("draw_sprite_tooltip too many names");
    }
    if (picturename[0]) {
        Pabc1->write(TooltipBuffer, 0, 14, "PICTURE:");
        char tmp[30];
        sprintf(tmp, "%s (%d)  ", picturename, distance);
        if (clipping == CLIP_GROUND) {
            strcat(tmp, "G");
        } else if (clipping == CLIP_SKY) {
            strcat(tmp, "S");
        } else {
            strcat(tmp, "U");
        }
        Pabc2->write(TooltipBuffer, 60, 14, tmp);
    }
    if (texturename[0] || maskname[0]) {
        Pabc1->write(TooltipBuffer, 0, 14, "TEXTURE:");
        Pabc2->write(TooltipBuffer, 60, 14, texturename);
        Pabc1->write(TooltipBuffer, 126, 14, "MASK:");
        char tmp[30];
        sprintf(tmp, "%s (%d)  ", maskname, distance);
        if (clipping == CLIP_GROUND) {
            strcat(tmp, "G");
        } else if (clipping == CLIP_SKY) {
            strcat(tmp, "S");
        } else {
            strcat(tmp, "U");
        }
        Pabc2->write(TooltipBuffer, 164, 14, tmp);
    }
    blit8(BufferMain, TooltipBuffer, 226, 2);
    blit_front(BufferMain, 226, 2, 540, 30);
}

// Show selected object tooltip
void draw_object_tooltip(ObjectType type, ObjectGravity gravity, int animation) {
    // Invalidate TooltipPictureName so that the tooltip will get updated when we switch back to a sprite
    strcpy(TooltipPictureName, "aaccbbdde");

    if (!TooltipBuffer) {
        TooltipBuffer = new pic8(400, 17);
    }
    TooltipBuffer->fill_box(BackgroundPaletteId);
    Pabc1->write(TooltipBuffer, 0, 14, "Object:");
    char tmp[50];
    if (type == TYPE_EXIT) {
        sprintf(tmp, "Exit");
    } else if (type == TYPE_START) {
        sprintf(tmp, "Start");
    } else if (type == TYPE_FOOD) {
        if (gravity == GRAVITY_NONE) {
            sprintf(tmp, "Food");
        } else if (gravity == GRAVITY_UP) {
            sprintf(tmp, "Grav. Up");
        } else if (gravity == GRAVITY_DOWN) {
            sprintf(tmp, "Grav. Down");
        } else if (gravity == GRAVITY_LEFT) {
            sprintf(tmp, "Grav. Left");
        } else if (gravity == GRAVITY_RIGHT) {
            sprintf(tmp, "Grav. Right");
        }
        Pabc1->write(TooltipBuffer, 130, 14, "Anim num:");
        char tmp2[10];
        sprintf(tmp2, "%d", animation + 1);
        Pabc2->write(TooltipBuffer, 193, 14, tmp2);
    } else if (type == TYPE_KILLER) {
        sprintf(tmp, "Killer");
    }
    Pabc2->write(TooltipBuffer, 50, 14, tmp);

    blit8(BufferMain, TooltipBuffer, 226, 2);
    blit_front(BufferMain, 226, 2, 540, 30);
}

// Draw the entire editor background
static void draw_editor_background() {
    // Entire screen blue
    BufferMain->fill_box(0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1, MenuPaletteId);
    // Entire screen border
    BufferMain->line(0, 0, SCREEN_WIDTH - 1, 0, MenuBorderPaletteId);
    BufferMain->line(0, SCREEN_HEIGHT - 1, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1, MenuBorderPaletteId);
    BufferMain->line(0, 0, 0, SCREEN_HEIGHT - 1, MenuBorderPaletteId);
    BufferMain->line(SCREEN_WIDTH - 1, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1, MenuBorderPaletteId);
    // Top section line
    BufferMain->line(0, EditorMenuY - 1, SCREEN_WIDTH - 1, EditorMenuY - 1, MenuBorderPaletteId);
    // Left section line
    BufferMain->line(EditorMenuX - 1, EditorMenuY, EditorMenuX - 1, SCREEN_HEIGHT - 1, MenuBorderPaletteId);
    // Left tools
    for (int i = 0; i < MenuLength; i++) {
        int x1 = 1;
        int y1 = EditorMenuY + i * EditorMenuDy + 1;
        int x2 = EditorMenuX - 2;
        int y2 = EditorMenuY + (i + 1) * EditorMenuDy - 1;
        if (i == CommandsLength + Tool) {
            BufferMain->fill_box(x1, y1, x2, y2, MenuSelectedToolPaletteId);
        }
        BufferMain->line(x1, y2 + 1, x2, y2 + 1, MenuBorderPaletteId);
        Pabc1->write(BufferMain, 5, EditorMenuY + i * EditorMenuDy + 14, MenuText[i]);
    }
    // Underline Save and *P*lay
    int x = 66;
    int y = EditorMenuY + 5 * EditorMenuDy + 15;
    BufferMain->line(x, y, x + 6, y, 247);
    // Underline *E*xit
    x = 13;
    y = EditorMenuY + 0 * EditorMenuDy + 15;
    BufferMain->line(x, y, x + 7, y, 247);
    // Underline *O*pen
    x = 5;
    y = EditorMenuY + 2 * EditorMenuDy + 15;
    BufferMain->line(x, y, x + 6, y, 247);
    // Underline *Z*oom Out
    x = 5;
    y = EditorMenuY + 8 * EditorMenuDy + 15;
    BufferMain->line(x, y, x + 7, y, 247);
    // Underline *S*ave
    x = 4;
    y = EditorMenuY + 4 * EditorMenuDy + 15;
    BufferMain->line(x, y, x + 7, y, 247);
}

// Render the editor
static void draw_editor(bool draw_background) {
    erase_mouse();

    // Make sure the sprite tooltip will be immediately updated
    TooltipMaskName[0] = 0;
    TooltipTextureName[0] = 0;
    TooltipPictureName[0] = 0;

    // Redraw the editor background if necessary
    if (draw_background) {
        draw_editor_background();
    }

    // Background of level
    BufferMain->fill_box(EditorMenuX, EditorMenuY, SCREEN_WIDTH - 2, SCREEN_HEIGHT - 2, BackgroundPaletteId);
    // Background of top tab
    BufferMain->fill_box(1, 1, SCREEN_WIDTH - 2, EditorMenuY - 2, BackgroundPaletteId);

    // Top tab
    Pabc1->write(BufferMain, 6, 15, "File:");
    strupr(State->editor_filename);
    int len = 0;
    int xfile = 41;
    if (State->editor_filename[0] == 0) {
        Pabc2->write(BufferMain, xfile, 15, "UNNAMED");
        len = Pabc2->len("UNNAMED");
    } else {
        Pabc2->write(BufferMain, xfile, 15, State->editor_filename);
        len = Pabc2->len(State->editor_filename);
    }
    if (LevelChanged) {
        Pabc1->write(BufferMain, xfile + len + 3, 15, "(Changed)");
    } else {
        Pabc1->write(BufferMain, xfile + len + 3, 15, "(Unchanged)");
    }

    draw_tooltip();

    Pabc1->write(BufferMain, 543, 15, "Zoom:");
    char text[30];
    sprintf(text, "%lf", get_zoom_value());
    if (*strstr(text, ".")) {
        *(strstr(text, ".") + 5) = 0;
    }
    if (strlen(text) < 7) {
        Pabc2->write(BufferMain, 584, 15, text);
    } else {
        Pabc2->write(BufferMain, 580, 15, text);
    }

    // Draw the level
    RedrawingEntireTopol = true;
    Ptop->render();
    // Redraw the selected polygon if we have it selected, with the dotted line
    if (Ppoly) {
        Ppoly->render_one_line(VertexIndex, VertexCreationDirectionPositive, false);
        Ppoly->render_one_line(VertexIndex, VertexCreationDirectionPositive, true);
    }
    RedrawingEntireTopol = false;

    blit_front(BufferMain);

    RedrawEditorCanvas = false;
    if (draw_background) {
        RedrawEntireEditor = false;
    }

    draw_mouse();

    // Add the sprite tooltip
    if (Tool == TOOL_CREATE_SPRITE) {
        if (!Plgr) {
            internal_error("draw_editor !Plgr");
        }
        draw_sprite_tooltip(Plgr->selected_picture_name, Plgr->selected_texture_name, Plgr->selected_mask_name);
    }
}

// Update the mouse shape and also add extra tooltips to the top of the editor
static void mouse_tooltip(int mouse_x, int mouse_y) {
    // Food tooltip
    if (Tool == TOOL_CREATE_FOOD) {
        draw_object_tooltip(TYPE_FOOD, DefaultGravity, DefaultAnimation);
        return;
    }
    // Sprite tooltip
    if (Tool == TOOL_CREATE_SPRITE) {
        if (!Plgr) {
            internal_error("mouse_tooltip !Plgr");
        }
        draw_sprite_tooltip(Plgr->selected_picture_name, Plgr->selected_texture_name, Plgr->selected_mask_name);
        return;
    }

    double x = pixel_to_meter_x(mouse_x);
    double y = pixel_to_meter_y(mouse_y);
    MouseShapeX = false;
    double distance = 1000000.0;
    if (Tool == TOOL_MOVE || Tool == TOOL_CREATE_VERT || Tool == TOOL_MOVE || Tool == TOOL_DELETE_VERT ||
        Tool == TOOL_DELETE_POLY) {
        // If there's a nearby vertex, then X
        if (Ptop->get_closest_vertex(x, y, &VertexIndex, &distance)) {
            MouseShapeX = true;
        }
    }
    object* pobj = nullptr;
    double distance_object;
    if (Tool == TOOL_MOVE || Tool == TOOL_DELETE_OBJECT) {
        // If there's a nearby object, then X
        pobj = Ptop->get_closest_object(x, y, &distance_object);
        if (pobj) {
            MouseShapeX = true;
            if (distance_object < distance) {
                distance = distance_object;
            } else {
                pobj = nullptr;
            }
        }
    }
    sprite* psprite = nullptr;
    if (Tool == TOOL_MOVE || Tool == TOOL_DELETE_SPRITE) {
        // If there's a nearby sprite, then X
        double distance_sprite;
        psprite = Ptop->get_closest_sprite(x, y, &distance_sprite);
        if (psprite) {
            MouseShapeX = true;
            if (distance_sprite < distance) {
                pobj = nullptr;
            } else {
                psprite = nullptr;
            }
        }
    }
    // Sprite tooltip
    if (psprite) {
        draw_sprite_tooltip(psprite->picture_name, psprite->texture_name, psprite->mask_name, psprite->distance,
                            psprite->clipping);
    }
    // Object tooltip
    if (pobj) {
        draw_object_tooltip(pobj->type, pobj->gravity, pobj->animation);
    }
    // Vertex (no tooltip)
    if (!psprite && !pobj) {
        draw_sprite_tooltip("", "", "");
    }
}

// Change tool
static void select_tool(ToolType tool) {
    if (tool == Tool) {
        return;
    }
    Tool = tool;
    draw_tool_help();
    invalidate_editor_gui_and_canvas();
}

// Main editor function
void editor() {
    if (!BufferMain) {
        internal_error("editor !BufferMain!");
    }
    Peditorpal->set();
    draw_editor_background();
    blit_front(BufferMain);

    MouseDrawn = false;
    draw_mouse();

    // Make sure we've completed enough levels
    if (completed_levels() < 5) {
        char tmp[50];
        if (completed_levels() > 1) {
            sprintf(tmp, "You have completed %d levels so far.", completed_levels());
        } else {
            sprintf(tmp, "You have completed %d level so far.", completed_levels());
        }
        dialog("You must complete at least 5 levels before you can use the editor!", tmp);
        return;
    }

    // Editor welcome dialog
    editor_window_welcome();
    LevelChanged = false;

    if (State->editor_filename[0] == 0) {
        load_level_editor(DEFAULT_LEVEL_NAME, false);
    } else {
        if (!load_level_editor(State->editor_filename, false)) {
            // Locked level, don't save level name
            State->editor_filename[0] = 0;
        }
    }

    Ppoly = nullptr;
    VertexIndex = 0;
    VertexCreationDirectionPositive = false;
    Pobj = nullptr;
    Psp = nullptr;

    Tool = TOOL_MOVE;
    draw_tool_help();

    zoom_fill();
    draw_editor(true);

    get_left_mouse_click();
    get_right_mouse_click();
    while (true) {
        while (keypress_in_buffer()) {
            int c = get_keypress();
            if (c == KEY_ESC) {
                if (Tool == TOOL_MOVE) {
                    tool_move_esc();
                }
                if (Tool == TOOL_ZOOM_IN) {
                    tool_zoom_in_esc();
                }
                if (Tool == TOOL_CREATE_VERT) {
                    tool_create_vertex_esc();
                }
            }
            if (c == ' ') {
                if (Tool == TOOL_CREATE_VERT) {
                    tool_create_vertex_space();
                }
            }
            if (c == KEY_ENTER) {
                if (Tool == TOOL_CREATE_VERT) {
                    tool_create_vertex_enter();
                }
            }
            if (!(Ppoly || Pobj || Psp || ZoomInTopLeft || NewTempPolygon)) {
                if (c == 'p') {
                    editor_play();
                }
                if (c == 'x') {
                    if (editor_exit_dialog()) {
                        erase_mouse();
                        return;
                    }
                }
                if (c == 'o') {
                    editor_window_open();
                }
                if (c == 's') {
                    editor_save(true);
                }
                if (c == 'z') {
                    editor_zoom_out();
                }
                // Undocumented screenshot button
                if (c == 'i') {
                    char tmp[20];
                    int i = 0;
                    while (true) {
                        if (i < 10) {
                            sprintf(tmp, "snap0%d.pcx", i);
                        } else {
                            sprintf(tmp, "snap%d.pcx", i);
                        }
                        if (access(tmp, 0) != 0) {
                            break;
                        }
                        i++;
                    }
                    BufferMain->save(tmp, Peditorpal_raw);
                }
            }
        }
        int left_click = get_left_mouse_click();
        int right_click = get_right_mouse_click();
        if (left_click || right_click) {
            int mouse_x = 0, mouse_y = 0;
            get_mouse_position(&mouse_x, &mouse_y);
            if (mouse_y < EditorMenuY) {
                mouse_y = EditorMenuY;
            }
            // If we are dragging something, disallow going over the tools on the left
            if ((Ppoly || Pobj || Psp || ZoomInTopLeft || NewTempPolygon) && mouse_x < EditorMenuX) {
                mouse_x = EditorMenuX;
                // TODO probably should change mouse behaviour in SDL
                // TODO in SDL, should prevent menu from being interacted with if we reach here
                set_mouse_position(mouse_x, mouse_y);
            }
            if (mouse_x != MouseX || mouse_y != MouseY) {
                erase_mouse();
                MouseX = mouse_x;
                MouseY = mouse_y;
                draw_mouse();
            }
            if (mouse_x < EditorMenuX) {
                for (int i = 0; i < MenuLength; i++) {
                    if (EditorMenuY + i * EditorMenuDy <= mouse_y && mouse_y < EditorMenuY + (i + 1) * EditorMenuDy) {
                        if (i == 0 && left_click) {
                            if (editor_exit_dialog()) {
                                erase_mouse();
                                return;
                            }
                        }
                        if (i == 0 && right_click) {
                            editor_help_exit();
                        }

                        if (i == 1 && left_click) {
                            editor_new();
                        }
                        if (i == 1 && right_click) {
                            editor_help_new();
                        }

                        if (i == 2 && left_click) {
                            editor_window_open();
                        }
                        if (i == 2 && right_click) {
                            editor_help_open();
                        }

                        if (i == 3 && left_click) {
                            editor_window_save_as(true);
                        }
                        if (i == 3 && right_click) {
                            editor_help_save_as();
                        }

                        if (i == 4 && left_click) {
                            editor_save(true);
                        }
                        if (i == 4 && right_click) {
                            editor_help_save();
                        }

                        if (i == 5 && left_click) {
                            editor_play();
                            Tool = TOOL_MOVE;
                        }
                        if (i == 5 && right_click) {
                            editor_help_play();
                        }

                        if (i == 6 && left_click) {
                            check_topology(true);
                        }
                        if (i == 6 && right_click) {
                            editor_help_check_topology();
                        }

                        if (i == 7 && left_click) {
                            editor_window_level_properties();
                        }
                        if (i == 7 && right_click) {
                            editor_help_properties();
                        }

                        if (i == 8 && left_click) {
                            editor_zoom_out();
                        }
                        if (i == 8 && right_click) {
                            editor_help_zoom_out();
                        }

                        if (i == 9 && left_click) {
                            zoom_fill();
                            invalidate_editor_canvas();
                        }
                        if (i == 9 && right_click) {
                            editor_help_zoom_fill();
                        }

                        if (i == 10 && left_click) {
                            editor_window_view_options();
                        }
                        if (i == 10 && right_click) {
                            editor_help_view_options();
                        }

                        if (i == 11) {
                            editor_help();
                        }

                        if (left_click) {
                            if (i >= CommandsLength && i < CommandsLength + ToolsLength) {
                                select_tool((ToolType)(i - CommandsLength));
                            }
                        } else {
                            if (i == CommandsLength + 0) {
                                editor_help_move();
                            }
                            if (i == CommandsLength + 1) {
                                editor_help_zoom_in();
                            }
                            if (i == CommandsLength + 2) {
                                editor_help_create_vertex();
                            }
                            if (i == CommandsLength + 3) {
                                editor_help_delete_vertex();
                            }
                            if (i == CommandsLength + 4) {
                                editor_help_delete_polygon();
                            }
                            if (i == CommandsLength + 5) {
                                editor_help_create_food();
                            }
                            if (i == CommandsLength + 6) {
                                editor_help_create_killer();
                            }
                            if (i == CommandsLength + 7) {
                                editor_help_delete_object();
                            }
                            if (i == CommandsLength + 8) {
                                editor_help_create_sprite();
                            }
                            if (i == CommandsLength + 9) {
                                editor_help_delete_sprite();
                            }
                        }
                    }
                }
            } else {
                if (Tool == TOOL_MOVE && left_click) {
                    tool_move_leftclick(mouse_x, mouse_y);
                }
                if (Tool == TOOL_MOVE && right_click) {
                    tool_move_rightclick(mouse_x, mouse_y);
                }
                if (Tool == TOOL_ZOOM_IN && left_click) {
                    tool_zoom_in_leftclick(mouse_x, mouse_y);
                }
                if (Tool == TOOL_ZOOM_IN && right_click) {
                    tool_zoom_in_esc();
                }
                if (Tool == TOOL_CREATE_VERT && left_click) {
                    tool_create_vertex_leftclick(mouse_x, mouse_y);
                }
                if (Tool == TOOL_CREATE_VERT && right_click) {
                    tool_create_vertex_esc();
                }
                if (Tool == TOOL_DELETE_VERT && left_click) {
                    tool_delete_vertex_leftclick(mouse_x, mouse_y);
                }
                if (Tool == TOOL_DELETE_POLY && left_click) {
                    tool_delete_polygon_leftclick(mouse_x, mouse_y);
                }
                if (Tool == TOOL_CREATE_FOOD && left_click) {
                    tool_create_object_leftclick(mouse_x, mouse_y, 1);
                }
                if (Tool == TOOL_CREATE_KILLER && left_click) {
                    tool_create_object_leftclick(mouse_x, mouse_y, 0);
                }
                if (Tool == TOOL_DELETE_OBJECT && left_click) {
                    tool_delete_object_leftclick(mouse_x, mouse_y);
                }
                if (Tool == TOOL_CREATE_SPRITE && left_click) {
                    tool_create_sprite_leftclick(mouse_x, mouse_y);
                }
                if (Tool == TOOL_CREATE_SPRITE && right_click) {
                    tool_create_sprite_rightclick();
                }
                if (Tool == TOOL_DELETE_SPRITE && left_click) {
                    tool_delete_sprite_leftclick(mouse_x, mouse_y);
                }
            }
        }

        if (RedrawEntireEditor || RedrawEditorCanvas) {
            if (RedrawEntireEditor) {
                draw_editor(true);
            } else {
                draw_editor(false);
            }
        }

        int mouse_x = 0, mouse_y = 0;
        get_mouse_position(&mouse_x, &mouse_y);
        if (mouse_y < EditorMenuY) {
            mouse_y = EditorMenuY;
        }
        if ((Ppoly || Pobj || Psp || ZoomInTopLeft || NewTempPolygon) && mouse_x < EditorMenuX) {
            mouse_x = EditorMenuX;
            set_mouse_position(mouse_x, mouse_y);
        }
        if (mouse_x == MouseX && mouse_y == MouseY) {
            continue;
        }
        if (Tool == TOOL_ZOOM_IN) {
            tool_zoom_in_mousemove(mouse_x, mouse_y);
            continue;
        }
        if (Tool == TOOL_CREATE_VERT && (Ppoly || NewTempPolygon)) {
            tool_create_vertex_mousemove(mouse_x, mouse_y);
            continue;
        }
        if (!Ppoly && !Pobj && !Psp) {
            erase_mouse();
            mouse_tooltip(mouse_x, mouse_y);
            MouseX = mouse_x;
            MouseY = mouse_y;
            draw_mouse();
        } else {
            if (Tool == TOOL_MOVE) {
                tool_move_mousemove(mouse_x, mouse_y);
            }
        }
    }
}
