#pragma once

#include "vekt2.h"

class pic8;
class abc8;
class anim;
class ddpal;

extern pic8* BufferMain;
extern pic8* BufferBall;
extern pic8* BackgroundTileMain;
extern pic8* BackgroundTileBall;
extern abc8* Pmenuabc;
extern anim* Phelmet;
extern ddpal* Pmenupal;
extern pic8* Tmpbuffer;
extern pic8* Pintro;

#define LINE_MAX_LENGTH 100
#define BLACK_ROW_PALETTE_ID 0xFE

/* Represents one line of text rendered in the menu */
struct text_line {
    char text[LINE_MAX_LENGTH + 1];
    int x;
    int y;
};

void init_menu_pictures1();
void init_menu_pictures2();
void render_balls(vect2 g, double r, pic8* forras);
void render_error(const char* text1, const char* text2, const char* text3);

/* Represents the menu */
class menu {
  public:
    int helmet_x;     // Position of red helmet
    int helmet_y;     // Position of red helmet
    text_line* lines; // Text to render
    int linecount;    // Total number of text entries
    bool cache_valid; // false if we need to re-render entire screen

    menu();
    ~menu();
    void add_line(const char* text, int x, int y);
    void add_line_centered(const char* text, int x, int y);
    void set_helmet(int x, int y);
    void clear();
    void render(bool skip_balls = false);
    int render_intro_scrolling(double time);
};