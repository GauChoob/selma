#include "sprite.h"
#include "pic8.h"
#include "w_v.h"
#include "all.h"

#define SPRITE_MAX_BUFFER 20000
static const int MaxConsecutiveCompression = 255;

// Count number of solid pixels starting from x, y, up to 255 or end of row
static int count_consecutive_solid_pixels(pic8* ppic, int x, int y, unsigned char transparency) {
    int count = 0;
    while (x < ppic->getxsize() && ppic->gpixel(x, y) != transparency && count < MaxConsecutiveCompression) {
        x++;
        count++;
    }
    return count;
}

// Count number of transparent pixels starting from x, y, up to 255 or end of row
static int count_consecutive_transparent_pixels(pic8* ppic, int x, int y, unsigned char transparency) {
    int count = 0;
    while (x < ppic->getxsize() && ppic->gpixel(x, y) == transparency && count < MaxConsecutiveCompression) {
        x++;
        count++;
    }
    return count;
}

// Generate transparency_data transparency data for a picture
// Transparency data:
//       ['K', length] -> the next length pixels are solid
//       ['N', length] -> the next length pixels are transparent
unsigned char* create_transparency_data(pic8* ppic, unsigned char transparency,
                                        unsigned short* ptransparency_data_length) {
    *ptransparency_data_length = 0;
    unsigned char* buffer = new unsigned char[SPRITE_MAX_BUFFER];
    if (!buffer) {
        external_error("create_transparency_data memory!");
        return nullptr;
    }
    int xsize = ppic->getxsize();
    int ysize = ppic->getysize();
    unsigned buffer_length = 0;
    for (int y = 0; y < ysize; y++) {
        int x = 0;
        while (x < xsize) {
            int solid_count = count_consecutive_solid_pixels(ppic, x, y, transparency);
            if (solid_count) {
                x += solid_count;
                buffer[buffer_length++] = 'K';
                buffer[buffer_length++] = solid_count;
            } else {
                int transparent_count = count_consecutive_transparent_pixels(ppic, x, y, transparency);
                x += transparent_count;
                buffer[buffer_length++] = 'N';
                buffer[buffer_length++] = transparent_count;
            }
            if (buffer_length >= SPRITE_MAX_BUFFER) {
                internal_error("create_transparency_data: Buffer too small!");
                delete buffer;
                return nullptr;
            }
        }
    }

    // Copy data to new buffer of appropriate size
    unsigned char* new_buffer = new unsigned char[buffer_length];
    if (!new_buffer) {
        external_error("create_transparency_data memory!");
        delete[] buffer;
        return nullptr;
    }
    memcpy(new_buffer, buffer, buffer_length);

    *ptransparency_data_length = buffer_length;

    delete[] buffer;
    return new_buffer;
}

// Generate transparency_data with provided transparency
void create_transparency_data(pic8* ppic, int transparency) {
    ppic->transparency_data = create_transparency_data(ppic, transparency, &ppic->transparency_data_length);
}

// Generate transparency_data with transparency being top-left corner
void create_transparency_data(pic8* ppic) {
    int transparency = ppic->gpixel(0, 0);
    create_transparency_data(ppic, transparency);
}
