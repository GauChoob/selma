#pragma once

void menu_play();
void loading_screen();
void replay_from_file(const char* filename);
int menu_level(int internal_index, bool default_choice_is_play_next, const char* time_message,
               const char* external_filename);
void update_top_ten(int time, char* time_message, int internal_index, const char* external_filename);
