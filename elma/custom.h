#pragma once

#include "valaszt2.h"
#include "w_di.h"

struct player_keys;

typedef int* pkey_array[NAVIGATOR_ENTRIES2_MAX + 1]; // List of pointers to keys

void menu_customize();
void menu_customize_player(pkey_array ppkey, player_keys* player_key_list, const char* label_A_or_B);