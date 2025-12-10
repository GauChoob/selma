#pragma once

#include <wtypes.h>

extern bool Reswdd;
extern HINSTANCE ghInstance;
extern HWND GhWnd;

void mv_check();
void do_exit();
double stopwatch_get();
void stopwatch_reset();
void internal_error(const char* text1, const char* text2 = nullptr, const char* text3 = nullptr);
void external_error(const char* text1, const char* text2 = nullptr, const char* text3 = nullptr);
int random_range(int divisor);
void get_mouse_position(int* x, int* y);
void set_mouse_position(int x, int y);
bool get_left_mouse_click();
bool get_right_mouse_click();