#pragma once

#include "piclist.h"
#include "topol.h"

class ddpal;
class abc8;
class polygon;
class topol;
class object;
class sprite;

enum ToolType {
    TOOL_MOVE = 0,
    TOOL_ZOOM_IN,
    TOOL_CREATE_VERT,
    TOOL_DELETE_VERT,
    TOOL_DELETE_POLY,
    TOOL_CREATE_FOOD,
    TOOL_CREATE_KILLER,
    TOOL_DELETE_OBJECT,
    TOOL_CREATE_SPRITE,
    TOOL_DELETE_SPRITE,
};

extern topol* Ptop;
extern ddpal* Peditorpal;
extern abc8 *Pabc1, *Pabc2;
extern polygon* Ppoly;
extern int VertexIndex;
extern bool VertexCreationDirectionPositive;
extern object* Pobj;
extern sprite* Psp;
extern bool LevelChanged;

extern ToolType Tool;
extern int MouseX, MouseY;
extern unsigned char BackgroundPaletteId, ClickBoxPaletteId;

void erase_mouse();
void draw_mouse();

void invalidate_editor_canvas();
void invalidate_editor_gui_and_canvas();

void draw_sprite_tooltip(const char* picturename, const char* texturename, const char* maskname, int distance = 0,
                         LgrClipping clipping = CLIP_UNCLIPPED);
void draw_object_tooltip(ObjectType type, ObjectGravity gravity, int animation);

void editor();
void create_editor_palette();

void draw_tooltip(const char* text = nullptr);