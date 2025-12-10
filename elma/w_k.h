#pragma once

class state;

#include "w_di.h"

#define MAX_KEYCODE 256

#define KEY_ESC 1
#define KEY_ENTER 0x190
#define KEY_UP 0x191
#define KEY_DOWN 0x192
#define KEY_LEFT 0x193
#define KEY_RIGHT 0x194
#define KEY_PGUP 0x195
#define KEY_PGDOWN 0x196
#define KEY_DEL 0x197
#define KEY_BACKSPACE 0x198

void keys_init();

int get_keypress();
void empty_keypress_buffer();
bool keypress_in_buffer();

bool is_key_down(DIK_Code keycode);
bool is_ctrl_alt_pressed();

void update_key_state();
void update_keypress_buffer();

void default_controls(state* pstate);
const char* dik_to_text(DIK_Code key);