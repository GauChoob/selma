#pragma once

class topol;

void menu_internal_topten(int level, bool single);
void menu_external_topten(topol* ptop, bool single);
void menu_besttimes_choose_single_or_multi();
void centiseconds_to_string(int time, char* text, bool display_hours);
