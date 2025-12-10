#pragma once

class pic8;

class affine_pic {
  public:
    unsigned char transparency;
    unsigned char* pixels;
    int xsize, ysize;
    int length;
    affine_pic(const char* pic8_name, pic8* ppic);
    ~affine_pic();
};