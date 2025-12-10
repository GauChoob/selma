#pragma once

class pic8;
typedef pic8* ptrpic8;

#define ABC8_USE_DEFAULT_SPACING -1000

class abc8 {
    ptrpic8* ppsprite;
    short* yoffset;
    int default_spacing;

  public:
    abc8(const char* filename);
    ~abc8();
    void add_codepoint(int codepoint, short y, pic8* ppic);
    void write(pic8* pdest, int x, int y, const char* text, int spacing = ABC8_USE_DEFAULT_SPACING);
    void write_centered(pic8* pdest, int x, int y, const char* text, int spacing = ABC8_USE_DEFAULT_SPACING);
    int len(const char* text, int spacing = ABC8_USE_DEFAULT_SPACING);
    void set_spacing(int spacing);
};
