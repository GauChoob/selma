#pragma once

#include <cstdio>

/* Clipping as used in .lev/.lgr files */
enum LgrClipping {
    CLIP_UNCLIPPED = 0,
    CLIP_GROUND = 1,
    CLIP_SKY = 2,
};

/* Image type as used in .lgr files */
enum ImageType {
    IMAGE_PICTURE = 100,
    IMAGE_TEXTURE = 101,
    IMAGE_MASK = 102,
};

/* Transparency of images as used in lgr files */
enum Transparency {
    TRANSPARENCY_SOLID = 10,   // Only valid for masks
    TRANSPARENCY_PALETTE = 11, // Palette ID #0 is transparent
    TRANSPARENCY_TOPLEFT = 12,
    TRANSPARENCY_TOPRIGHT = 13,
    TRANSPARENCY_BOTTOMLEFT = 14,
    TRANSPARENCY_BOTTOMRIGHT = 15,
};

class piclist {
  public:
    int length;                        // Number of elements
    char names[3010][10];              // Image name without .pcx
    ImageType types[3010];             // 100=picture, 101=texture, 102=mask
    int distances[3010];               // Default distance 1-999
    LgrClipping clippings[3010];          // Default clipping
    Transparency transparencies[3010]; // Image transparency

    piclist(FILE* h);
    int get_index(const char* name);
};