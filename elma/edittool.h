#pragma once

#include "topol.h"

extern ObjectGravity DefaultGravity;
extern int DefaultAnimation;

extern bool NewTempPolygon;

extern bool ZoomInTopLeft;

void draw_tool_help();

void tool_move_leftclick(int mouse_x, int mouse_y);
void tool_move_rightclick(int mouse_x, int mouse_y);
void tool_move_esc();
void tool_move_mousemove(int mouse_x, int mouse_y);

void tool_create_vertex_leftclick(int mouse_x, int mouse_y);
void tool_create_vertex_esc();
void tool_create_vertex_space();
void tool_create_vertex_enter();
void tool_create_vertex_mousemove(int mouse_x, int mouse_y);

void tool_delete_vertex_leftclick(int mouse_x, int mouse_y);

void tool_delete_polygon_leftclick(int mouse_x, int mouse_y);

void tool_create_object_leftclick(int mouse_x, int mouse_y, int food);
void tool_delete_object_leftclick(int mouse_x, int mouse_y);

void tool_create_sprite_rightclick();
void tool_create_sprite_leftclick(int mouse_x, int mouse_y);
void tool_delete_sprite_leftclick(int mouse_x, int mouse_y);

void tool_zoom_in_leftclick(int mouse_x, int mouse_y);
void tool_zoom_in_esc();
void tool_zoom_in_mousemove(int mouse_x, int mouse_y);
