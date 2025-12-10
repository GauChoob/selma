#pragma once

#include <cstdio>

class ddpal;
class pic8;
typedef unsigned char* puchar;

#define PIC8_BLIT_ALL -10000

void blit8(pic8* pd, pic8* ps, int x = 0, int y = 0, int x1 = PIC8_BLIT_ALL, int y1 = PIC8_BLIT_ALL,
           int x2 = PIC8_BLIT_ALL, int y2 = PIC8_BLIT_ALL);

class pic8 {
  public:
    friend void blit8(pic8* pd, pic8* ps, int x, int y, int x1, int y1, int x2, int y2);
    friend void create_transparency_data(pic8* ppic, int index);
    friend void create_transparency_data(pic8* ppic);

  protected:
    void allocate(int xsize, int ysize);
    void sprite_open(const char* filename, FILE* h);
    int sprite_save(const char* filename, FILE* h);
    void pcx_open(const char* filename, FILE* h);
    int pcx_save(const char* filename, unsigned char* pal);

  public:
    int xsize, ysize;
    puchar* rows;

  private:
    unsigned char* pixels;
    unsigned char* transparency_data;
    unsigned short transparency_data_length;

  public:
    pic8(int xsize, int ysize);
    pic8(const char* filename, FILE* h = nullptr);
    ~pic8();
    int save(const char* filename, unsigned char* pal = nullptr, FILE* h = nullptr);
    int getxsize();
    int getysize();
    void ppixel(int x, int y, unsigned char index);
    unsigned char gpixel(int x, int y);
    unsigned char* getptr(int y); // TODO delete this function
    void fill_box(unsigned char index);
    void fill_box(int x1, int y1, int x2, int y2, unsigned char index);
    void line(int x1, int y1, int x2, int y2, unsigned char index);
    void timer_vertical_line(int x, int y, int size, unsigned char* lookup);
    void timer_horizontal_line(int x, int y, int size, unsigned char* lookup);
    void subview(int x1, int y1, int x2, int y2, pic8* ppic);
};

int pcxtopal(const char* filename, unsigned char* pal);
int pcxtopal(const char* filename, ddpal** ppddpal);

// Unused copy/paste with scaling:
void scale8(pic8* pdest, pic8* psour, int x1, int y1, int x2, int y2);
void scale8(pic8* pdest, pic8* psour);
