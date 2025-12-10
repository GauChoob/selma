#include "pic8.h"
#include "qopen.h"
#include "w_dd.h"
#include "w_v.h"
#include "all.h"

// Allocate memory for picture
// TODO: increase max dimensions from 2^16 to 2^32
void pic8::allocate(int xsizep, int ysizep) {
    if (rows || pixels) {
        internal_error("pic8::allocated twice!");
        return;
    }
    xsize = short(xsizep);
    ysize = short(ysizep);
    if (xsizep % 4) {
        xsizep += 4 - xsizep % 4;
    }
    if (xsizep <= 0 || ysizep <= 0) {
        internal_error("pic8::allocated invalid sizes!");
        return;
    }
    // Allocate pixel array
    pixels = new unsigned char[xsizep * ysizep];
    // Allocate a list of references to each row
    rows = new puchar[(unsigned int)(ysizep)];
    if (!rows || !pixels) {
        external_error("pic8::alloc memory!");
        return;
    }
    memset(pixels, 0, sizeof(unsigned char) * xsizep * ysizep);
    // Map the pixel array to the array of rows
    for (int i = 0; i < ysizep; i++) {
        rows[i] = pixels + i * xsizep;
    }
}

pic8::~pic8() {
    if (rows) {
        delete rows;
    }
    if (pixels) {
        delete pixels;
    }
    if (transparency_data) {
        delete transparency_data;
    }
}

// Initialize a blank picture
pic8::pic8(int xsizep, int ysizep) {
    rows = nullptr;
    pixels = nullptr;
    transparency_data = nullptr;
    transparency_data_length = 0;
    allocate(xsizep, ysizep);
}

// Initialize a picture from file
pic8::pic8(const char* filename, FILE* h) {
    rows = nullptr;
    pixels = nullptr;
    transparency_data = nullptr;
    transparency_data_length = 0;
    int i = strlen(filename) - 1;
    while (i >= 0) {
        if (filename[i] == '.') {
            if (strcmpi(filename + i, ".spr") == 0) {
                sprite_open(filename, h);
                return;
            }
            if (strcmpi(filename + i, ".pcx") == 0) {
                pcx_open(filename, h);
                return;
            }
            internal_error("pic8 unknown file extension: ", filename);
            return;
        }
        i--;
    }
    internal_error("pic8 could not find file extension: ", filename);
}

// Save a picture
int pic8::save(const char* filename, unsigned char* pal, FILE* h) {
    int i = 0;
    while (filename[i]) {
        if (filename[i] == '.') {
            if (strcmpi(filename + i, ".spr") == 0) {
                return sprite_save(filename, h);
            }
            if (strcmpi(filename + i, ".pcx") == 0) {
                return pcx_save(filename, pal);
            }
            internal_error("pic8::save unknown file extension: ", filename);
            return 0;
        }
        i++;
    }
    internal_error("pic8::save could not find file extension: ", filename);
    return 0;
}

int pic8::getxsize() { return xsize; }

int pic8::getysize() { return ysize; }

// Put pixel
void pic8::ppixel(int x, int y, unsigned char index) {
    if (x < 0 || x >= xsize || y < 0 || y >= ysize) {
        return;
    }
    rows[y][x] = index;
    return;
}

// Get pixel
unsigned char pic8::gpixel(int x, int y) {
    if (x < 0 || x >= xsize || y < 0 || y >= ysize) {
        return 0;
    }
    return rows[y][x];
}

// TODO delete this function
unsigned char* pic8::getptr(int y) { return rows[y]; }

void pic8::fill_box(unsigned char index) { fill_box(0, 0, getxsize() - 1, getysize() - 1, index); }

void pic8::fill_box(int x1, int y1, int x2, int y2, unsigned char index) {
    if (x1 > x2) {
        int tmp = x1;
        x1 = x2;
        x2 = tmp;
    }
    if (y1 > y2) {
        int tmp = y1;
        y1 = y2;
        y2 = tmp;
    }
    if (x1 < 0) {
        x1 = 0;
    }
    if (y1 < 0) {
        y1 = 0;
    }
    if (x2 >= xsize) {
        x2 = xsize - 1;
    }
    if (y2 >= ysize) {
        y2 = ysize - 1;
    }
    int xhossz = x2 - x1 + 1;
    for (int y = y1; y <= y2; y++) {
        memset(rows[y] + x1, index, xhossz);
    }
}

// Draw horizontal line for timer, using the provided palette map
void pic8::timer_horizontal_line(int x, int y, int size, unsigned char* lookup) {
#ifdef PIC8TEST
    if (x < 0 || y < 0 || x + size - 1 >= xsize || y >= ysize) {
        internal_error("pic8::timer_horizontal_line x/y out of range!");
    }
#endif
    unsigned char* psor = rows[y];
    for (int i = 0; i < size; i++) {
        psor[x + i] = lookup[psor[x + i]];
    }
}

// Draw vertical line for timer, using the provided palette map
void pic8::timer_vertical_line(int x, int y, int size, unsigned char* lookup) {
#ifdef PIC8TEST
    if (x < 0 || y < 0 || x >= xsize || y + size - 1 >= ysize) {
        internal_error("pic8::timer_vertical_line x/y out of range!");
    }
#endif
    for (int i = 0; i < size; i++) {
        unsigned char* row = rows[y + i];
        row[x] = lookup[row[x]];
    }
}

// Read a .spr file
// char Header[1] == 0x2D
// short xsize
// short ysize
// unsigned char raw_palette_data[xsize*ysize]
// char spriteheader[7] == "SPRITE"
// short transparency_data_length
// unsigned char transparency_data[transparency_data_length] (sprite transparency data)
// Transparency data:
//       ['K', length] -> the next length pixels are solid
//       ['N', length] -> the next length pixels are transparent
void pic8::sprite_open(const char* filename, FILE* h) {
    bool h_provided = true;
    if (!h) {
        h_provided = false;
        h = qopen(filename, "rb");
        if (!h) {
            internal_error("Failed to open sprite file!: ", filename);
            return;
        }
    }
    // Header
    unsigned char c = 0;
    if (fread(&c, 1, 1, h) != 1) {
        internal_error("Error reading sprite file: ", filename);
        if (!h_provided) {
            qclose(h);
        }
        return;
    }
    if (c != 0x2d) {
        internal_error("Sprite file header invalid: ", filename);
        if (!h_provided) {
            qclose(h);
        }
        return;
    }

    unsigned short xsize_short = -1;
    unsigned short ysize_short = -1;
    if (fread(&xsize_short, 2, 1, h) != 1 || fread(&ysize_short, 2, 1, h) != 1) {
        internal_error("Error reading sprite file: ", filename);
        if (!h_provided) {
            qclose(h);
        }
        return;
    }
    xsize = xsize_short;
    ysize = ysize_short;
    if (xsize < 1 || ysize < 1) {
        internal_error("Sprite file xsize/ysize invalid: ", filename);
        if (!h_provided) {
            qclose(h);
        }
        return;
    }
    allocate(xsize, ysize);

    for (int y = 0; y < ysize; y++) {
        if (fread(rows[y], xsize, 1, h) != 1) {
            internal_error("Error reading sprite file: ", filename);
            if (!h_provided) {
                qclose(h);
            }
            return;
        }
    }

    char tmp[10] = "";
    if (fread(tmp, 7, 1, h) != 1) {
        internal_error("Error reading sprite file: ", filename);
        if (!h_provided) {
            qclose(h);
        }
        return;
    }
    if (strcmp(tmp, "SPRITE") != 0) {
        internal_error("Sprite file data header invalid: ", filename);
        if (!h_provided) {
            qclose(h);
        }
        return;
    }

    transparency_data_length = -1;
    if (fread(&transparency_data_length, 2, 1, h) != 1) {
        internal_error("Error reading sprite file: ", filename);
        if (!h_provided) {
            qclose(h);
        }
        return;
    }
    if (transparency_data_length < 1) {
        internal_error("Sprite file transparency data length invalid: ", filename);
        if (!h_provided) {
            qclose(h);
        }
        return;
    }

    transparency_data = new unsigned char[transparency_data_length];
    if (!transparency_data) {
        internal_error("Memory! Could not allocate memory for sprite file: ", filename);
        if (!h_provided) {
            qclose(h);
        }
        return;
    }
    if (fread(transparency_data, transparency_data_length, 1, h) != 1) {
        internal_error("Error reading sprite file transparency data: ", filename);
        if (!h_provided) {
            qclose(h);
        }
        return;
    }
    if (!h_provided) {
        qclose(h);
    }
}

// Save a sprite file
int pic8::sprite_save(const char* filename, FILE* h) {
    bool h_provided = true;
    if (!h) {
        h_provided = false;
        h = fopen(filename, "wb");
        if (!h) {
            internal_error("pic8::sprite_save failed to open file: ", filename);
            return 0;
        }
    }
    unsigned char c = 0x2d;
    if (fwrite(&c, 1, 1, h) != 1 || fwrite(&xsize, 2, 1, h) != 1 || fwrite(&ysize, 2, 1, h) != 1) {
        internal_error("pic8::sprite_save failed to write to file: ", filename);
        if (!h_provided) {
            fclose(h);
        }
        return 0;
    }

    for (int y = 0; y < ysize; y++) {
        if (fwrite(rows[y], xsize, 1, h) != 1) {
            internal_error("pic8::sprite_save failed to write to file: ", filename);
            if (!h_provided) {
                fclose(h);
            }
            return 0;
        }
    }

    if (fwrite("SPRITE", 7, 1, h) != 1 || fwrite(&transparency_data_length, 2, 1, h) != 1 ||
        fwrite(transparency_data, transparency_data_length, 1, h) != 1) {
        internal_error("pic8::sprite_save failed to write to file: ", filename);
        if (!h_provided) {
            fclose(h);
        }
        return 0;
    }
    if (!h_provided) {
        fclose(h);
    }
    return 1;
}

// Pcx header
struct pcxdescriptor {
    unsigned char ManufactId, VersionNum, EncodingTech, BitsPerPlane;
    short Xmin, Ymin, Xmax, Ymax;
    short HorRes, VertRes;
    unsigned char ColorMap[48], Reserved, NumberOfBitPlanes;
    short BytesPerScanLine, PaletteInf;
    unsigned char Padding[127 - 70 + 1];
};

void pic8::pcx_open(const char* filename, FILE* h) {
    bool h_not_provided = false;
    if (!h) {
        h_not_provided = true;
        h = qopen(filename, "rb");
        if (!h) {
            internal_error("Failed to open PCX file!: ", filename);
        }
    }

    pcxdescriptor desc;
    if (fread(&desc, sizeof(desc), 1, h) != 1) {
        internal_error("Failed to read PCX file: ", filename);
    }
    if ((desc.VersionNum != 5) || (desc.ManufactId != 10) || (desc.EncodingTech != 1) || (desc.BitsPerPlane != 8) ||
        (desc.NumberOfBitPlanes != 1)) {
        internal_error("PCX file header invalid or not supported: ", filename);
    }
    allocate(desc.Xmax - desc.Xmin + 1, desc.Ymax - desc.Ymin + 1);
    for (int y = 0; y < ysize; y++) {
        short nnn = 0, ccc, iii;
        do {
            unsigned char index;
            int l = fread(&index, 1, 1, h);
            ccc = index;
            if (l != 1) {
                internal_error("Failed to read PCX file: ", filename);
            }

            if ((ccc & 0xc0) == 0xc0) {
                iii = ccc & (short)0x3f;
                l = fread(&index, 1, 1, h);
                ccc = index;
                if (l != 1) {
                    internal_error("Failed to read PCX file: ", filename);
                }

                while (iii--) {
                    if (nnn < xsize) {
                        ppixel(nnn, y, (unsigned char)ccc);
                    }
                    nnn++;
                }
            } else {
                if (nnn < xsize) {
                    ppixel(nnn, y, (unsigned char)ccc);
                }
                nnn++;
            }
        } while (nnn < desc.BytesPerScanLine);
    }

    if (h_not_provided) {
        qclose(h);
    }
}

// Get the number of times the same pixel palette ID repeats, stopping at end of scanline
static int numberofrepeats(pic8* ppic, int x, int y, int xsize) {
    unsigned char index = ppic->gpixel(x, y);
    x++;
    int db = 1;
    while (x < xsize && ppic->gpixel(x, y) == index) {
        x++;
        db++;
    }
    return db;
}

// Write a pcx file
// Strictly respects pcx convention: Only compresses palette IDs 0-63 instead of 0-191
// Does not enforce the width to be an even number however
// If no palette provided, use a palette of all 00 bytes
int pic8::pcx_save(const char* filename, unsigned char* pal) {
    FILE* h = fopen(filename, "wb");
    if (!h) {
        internal_error("pcx_save failed to open file: ", filename);
        return 0;
    }
    // Write header
    pcxdescriptor desc;
    desc.ManufactId = 10;
    desc.VersionNum = 5;
    desc.EncodingTech = 1;
    desc.BitsPerPlane = 8;
    desc.Xmin = desc.Ymin = 0;
    desc.Xmax = (short)(xsize - 1);
    desc.Ymax = (short)(ysize - 1);
    desc.HorRes = 10;
    desc.VertRes = 10;
    desc.Reserved = 0;
    desc.NumberOfBitPlanes = 1;
    desc.BytesPerScanLine = xsize;
    desc.PaletteInf = 1;
    if (fwrite(&desc, sizeof(desc), 1, h) != 1) {
        internal_error("pcx_save failed to write header to file", filename);
        fclose(h);
        return 0;
    }
    // Write pixel data
    for (int y = 0; y < ysize; y++) {
        int x = 0;
        while (x < xsize) {
            int i = numberofrepeats(this, x, y, xsize);
            if (i > 1) {
                if (i > 63) {
                    i = 63;
                }
                unsigned char controll = (unsigned char)(i + 192);
                if (fwrite(&controll, 1, 1, h) != 1) {
                    internal_error("pcx_save failed to write to file: ", filename);
                    fclose(h);
                    return 0;
                }
                unsigned char index = gpixel(x, y);
                if (fwrite(&index, 1, 1, h) != 1) {
                    internal_error("pcx_save failed to write to file: ", filename);
                    fclose(h);
                    return 0;
                }
                x += i;
            } else {
                unsigned char index = gpixel(x, y);
                if (index < 64) {
                    if (fwrite(&index, 1, 1, h) != 1) {
                        internal_error("pcx_save failed to write to file: ", filename);
                        fclose(h);
                        return 0;
                    }
                } else {
                    unsigned char controll = 193;
                    if (fwrite(&controll, 1, 1, h) != 1) {
                        internal_error("pcx_save failed to write to file: ", filename);
                        fclose(h);
                        return 0;
                    }
                    index = gpixel(x, y);
                    if (fwrite(&index, 1, 1, h) != 1) {
                        internal_error("pcx_save failed to write to file: ", filename);
                        fclose(h);
                        return 0;
                    }
                }
                x++;
            }
        }
    }
    // Write palette
    unsigned char magicnumber = 0x0c;
    if (fwrite(&magicnumber, 1, 1, h) != 1) {
        internal_error("pcx_save failed to write to file: ", filename);
        fclose(h);
        return 0;
    }
    if (pal) {
        for (int i = 0; i < 768; i++) {
            unsigned char c = (unsigned char)(pal[i] << 2);
            if (fwrite(&c, 1, 1, h) != 1) {
                internal_error("pcx_save failed to write to file: ", filename);
                fclose(h);
                return 0;
            }
        }
    } else {
        for (int i = 0; i < 256; i++) {
            unsigned char c = (unsigned char)i;
            for (int j = 0; j < 3; j++) {
                if (fwrite(&c, 1, 1, h) != 1) {
                    internal_error("pcx_save failed to write to file: ", filename);
                    fclose(h);
                    return 0;
                }
            }
        }
    }

    fclose(h);
    return 1;
}

// Paste ps (x1, y1, x2, y2) into pd at (x, y)
void blit8(pic8* pd, pic8* ps, int x, int y, int x1, int y1, int x2, int y2) {
#ifdef PIC8TEST
    if (y2 == PIC8_BLIT_ALL && (x1 != PIC8_BLIT_ALL || y1 != PIC8_BLIT_ALL || x2 != PIC8_BLIT_ALL)) {
        internal_error("blit8 y2 == PIC8_BLIT_ALL, but x1/y1/x2 are not!");
        return;
    }
    if (!pd || !ps) {
        internal_error("blit8 missing pd or ps!");
        return;
    }
#endif
    // Cannot copy into a picture with transparency
    if (pd->transparency_data) {
        internal_error("blit8 destination has transparency_data!");
        return;
    }
    if (x1 == PIC8_BLIT_ALL) {
        // Copy entire source picture
        x1 = y1 = 0;
        x2 = ps->xsize - 1;
        y2 = ps->ysize - 1;
    } else {
        if (x2 < x1) {
            int tmp = x1;
            x1 = x2;
            x2 = tmp;
        }
        if (y2 < y1) {
            int tmp = y1;
            y1 = y2;
            y2 = tmp;
        }
    }
    // Make sure we don't grab pixels that are out of range of source picture
    if (x1 < 0) {
        x += -x1;
        x1 = 0;
    }
    if (x2 >= ps->xsize) {
        x -= x2 - (ps->xsize - 1);
        x2 = ps->xsize - 1;
    }
    // Make sure we don't grab pixels that are out of range of destination picture
    if (x < 0) {
        x1 += -x;
        x = 0;
    }
    if (x + (x2 - x1) >= pd->xsize) {
        x2 -= x + (x2 - x1) - (pd->xsize - 1);
    }
    if (x1 > x2) {
        return;
    }

    // Make sure we don't grab pixels that are out of range of source picture
    if (y1 < 0) {
        y += -y1;
        y1 = 0;
    }
    if (y2 >= ps->ysize) {
        y -= y2 - (ps->ysize - 1);
        y2 = ps->ysize - 1;
    }
    // Make sure we don't grab pixels that are out of range of destination picture
    if (y < 0) {
        y1 += -y;
        y = 0;
    }
    if (y + (y2 - y1) >= pd->ysize) {
        y2 -= y + (y2 - y1) - (pd->ysize - 1);
    }
    if (y1 > y2) {
        return;
    }

    if (ps->transparency_data) {
        // Skip transparent pixels of source image
        unsigned buf = 0;
        unsigned char* buffer = ps->transparency_data;
        int desty = y - y1;
        for (int sy = 0; sy < ps->ysize; sy++) {
            int y_in_range = 1;
            if (sy < y1 || sy > y2) {
                y_in_range = 0;
            }
            int sx = 0;
            while (sx < ps->xsize) {
                switch (buffer[buf++]) {
                case 'K':
                    if (y_in_range) {
                        if (sx < x1 || sx + buffer[buf] - 1 > x2) {
                            if (!(sx > x2 || sx + buffer[buf] - 1 < x1)) {
                                int xstart = sx;
                                int xend = sx + buffer[buf] - 1;
                                if (xstart < x1) {
                                    xstart = x1;
                                }
                                if (xend > x2) {
                                    xend = x2;
                                }
                                memcpy(&pd->rows[desty][x + xstart - x1], &ps->rows[sy][xstart], xend - xstart + 1);
                            }
                        } else {
                            memcpy(&pd->rows[desty][x + sx - x1], &ps->rows[sy][sx], buffer[buf]);
                        }
                    }
                    sx += buffer[buf++];
                    break;
                case 'N':
                    sx += buffer[buf++];
                    break;
                default:
                    internal_error("Sprite blit8 unknown data block!");
                    return;
                }
            }
            desty++;
        }
        return;
    }

    // No transparent pixels, just copy everything
    int width = x2 - x1 + 1;
    int dfy = y;
    for (int fy = y1; fy <= y2; fy++) {
        memcpy(&pd->rows[dfy++][x], &ps->rows[fy][x1], width);
    }
}

// Load the pcx's palette into an unsigned char array
int pcxtopal(const char* filename, unsigned char* pal) {
    FILE* h = qopen(filename, "rb");
    if (!h) {
        internal_error("pcxtopal failed to open file: ", filename);
        return 0;
    }
    int l = -769;
    if (qseek(h, l, SEEK_END) != 0) {
        internal_error("pcxtopal failed to seek to palette data: ", filename);
        qclose(h);
        return 0;
    }
    char c;
    l = fread(&c, 1, 1, h);
    if (l != 1) {
        internal_error("pcxtopal failed to read file: ", filename);
        qclose(h);
        return 0;
    }
    if (c != 0x0c) {
        internal_error("pcxtopal palette data header invalid: ", filename);
        qclose(h);
        return 0;
    }
    if (fread(pal, 768, 1, h) != 1) {
        internal_error("pcxtopal failed to read file: ", filename);
        qclose(h);
        return 0;
    }
    for (int i = 0; i < 768; i++) {
        pal[i] = (unsigned char)(pal[i] >> 2);
    }
    qclose(h);
    return 1;
}

// Load the pcx's palette into a ddpal class
int pcxtopal(const char* filename, ddpal** ppddpal) {
    unsigned char pal[768];
    pcxtopal(filename, pal);
    if (strcmp(filename, "intro.pcx") == 0) {
        pal[2] = 0;
        pal[1] = 0;
        pal[0] = 0;
    }
    *ppddpal = new ddpal(pal);
    return 1;
}

// Copy/paste with scaling (unused)
void scale8(pic8* pdest, pic8* psour, int x1, int y1, int x2, int y2) {
#ifdef PIC8TEST
    if (!pdest || !psour) {
        internal_error("scale8 !pdest || !psour!");
    }
#endif

    if (x1 > x2) {
        int tmp = x1;
        x1 = x2;
        x2 = tmp;
    }
    if (y1 > y2) {
        int tmp = y1;
        y1 = y2;
        y2 = tmp;
    }

#ifdef PIC8TEST
    if (x1 < 0 || y1 < 0 || x2 >= pdest->getxsize() || y2 >= pdest->getysize()) {
        internal_error("pic8::scale8 x1 < 0 || y1 < 0 || x2 >= xsize || y2 >= ysize!");
    }
#endif

    int xsd = x2 - x1 + 1;
    int ysd = y2 - y1 + 1;
    int xss = psour->getxsize();
    int yss = psour->getysize();
    double s_per_d_y = (double)yss / ysd;
    double s_per_d_x = (double)xss / xsd;
    for (int y = 0; y < ysd; y++) {
        int sy = (int)((y + 0.5) * s_per_d_y);
        for (int x = 0; x < xsd; x++) {
            int sx = (int)((x + 0.5) * s_per_d_x);
            unsigned char c = psour->gpixel(sx, sy);
            pdest->ppixel(x1 + x, y1 + y, c);
        }
    }
}

// Copy/paste with scaling (unused)
void scale8(pic8* pdest, pic8* psour) { scale8(pdest, psour, 0, 0, pdest->getxsize() - 1, pdest->getysize() - 1); }

// Draw a horizontal or vertical line
void pic8::line(int x1, int y1, int x2, int y2, unsigned char index) {
    if (x2 < x1) {
        int tmp = x1;
        x1 = x2;
        x2 = tmp;
    }
    if (y2 < y1) {
        int tmp = y1;
        y1 = y2;
        y2 = tmp;
    }
    if (x1 == x2) {
        for (int y = y1; y <= y2; y++) {
            ppixel(x1, y, index);
        }
        return;
    }
    if (y1 == y2) {
        for (int x = x1; x <= x2; x++) {
            ppixel(x, y1, index);
        }
        return;
    }
    internal_error("pic8::line diagonal lines not implemented!");
}

// Modify the current picture to act as a subview of ppic
void pic8::subview(int x1, int y1, int x2, int y2, pic8* ppic) {
    xsize = x2 - x1 + 1;
    ysize = y2 - y1 + 1;
    for (int i = 0; i < ysize; i++) {
        rows[i] = ppic->rows[y1 + i] + x1;
    }
}
