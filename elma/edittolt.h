#pragma once

#include "topol.h"

class sprite;
class polygon;

void editor_window_open();
bool editor_window_save_as(bool locked_option);
bool editor_save(bool locked_option);
void editor_new();
void editor_window_choose_sprite();
bool editor_window_choose_lgr(char* lgrname);
void editor_window_set_sprite_properties(sprite* psp);
void editor_window_set_polygon_properties(polygon* ppoly);
void editor_window_set_food_properties(const char* title, ObjectGravity* pgravity, int* panimation);
void editor_window_level_properties();
void editor_window_view_options();
void editor_window_prompt_levelname(char* levelname);
void editor_window_welcome();

extern bool DisplayGrassPolygons;
extern bool DisplayPolygons;
extern bool DisplayObjects;