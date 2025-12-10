#include "abc8.h"
#include "qopen.h"
#include "menukep.h"
#include "pic8.h"
#include "w_v.h"
#include "all.h"

// Bitmap Font Class

#ifdef TEST
static bool ThrowErrorIfMissingCodepoint = true;
#else
static bool ThrowErrorIfMissingCodepoint = false;
#endif

// Load an .abc font from elma.res
abc8::abc8(const char* filename) {
    // Init
    default_spacing = 0;
    ppsprite = nullptr;
    yoffset = nullptr;
    ppsprite = new ptrpic8[256];
    if (!ppsprite) {
        external_error("memory");
        return;
    }
    for (int i = 0; i < 256; i++) {
        ppsprite[i] = nullptr;
    }
    yoffset = new short[256];
    if (!yoffset) {
        external_error("memory");
        return;
    }
    for (int i = 0; i < 256; i++) {
        yoffset[i] = 0;
    }

    // Read file
    FILE* h = qopen(filename, "rb");
    if (!h) {
        internal_error("Could not open abc8 file: ", filename);
        return;
    }
    // Header: "RA1"
    char tmp[20] = "";
    if (fread(tmp, 4, 1, h) != 1) {
        internal_error("Could not read abc8 file: ", filename);
        qclose(h);
        return;
    }
    if (strcmp(tmp, "RA1") != 0) {
        internal_error("Invalid abc8 file header: ", filename);
        qclose(h);
        return;
    }
    // Number of images
    short spritecount = 0;
    if (fread(&spritecount, 2, 1, h) != 1) {
        internal_error("Could not read abc8 file: ", filename);
        qclose(h);
        return;
    }
    if (spritecount <= 0 || spritecount > 256) {
        internal_error("Invalid codepoint count for abc8 file: ", filename);
    }
    // For each image
    for (int i = 0; i < spritecount; i++) {
        // Header: "EGYMIX"
        if (fread(tmp, 7, 1, h) != 1) {
            internal_error("Could not read abc8 file: ", filename);
            qclose(h);
            return;
        }
        if (strcmp(tmp, "EGYMIX") != 0) {
            internal_error("Invalid sprite header in abc8 file: ", filename);
            qclose(h);
            return;
        }
        // ASCII codepoint
        unsigned char c = -1;
        if (fread(&c, 1, 1, h) != 1) {
            internal_error("Could not read abc8 file: ", filename);
            qclose(h);
            return;
        }
        // y-displacement of image
        if (fread(&yoffset[c], 2, 1, h) != 1) {
            internal_error("Could not read abc8 file: ", filename);
            qclose(h);
            return;
        }
        if (ppsprite[c]) {
            internal_error("Duplicate codepoint in abc8 file: ", filename);
            return;
        }
        // Load .spr image
        ppsprite[c] = new pic8(".spr", h);
    }
    qclose(h);
}

abc8::~abc8() {
    if (ppsprite) {
        for (int i = 0; i < 256; i++) {
            if (ppsprite[i]) {
                delete ppsprite[i];
                ppsprite[i] = nullptr;
            }
        }
        delete ppsprite;
        ppsprite = nullptr;
    }
    if (yoffset) {
        delete yoffset;
        yoffset = nullptr;
    }
}

void abc8::add_codepoint(int codepoint, short y, pic8* ppic) {
    if (ppsprite[codepoint]) {
        internal_error("add_codepoint: Duplicate codepoint");
        return;
    }
    ppsprite[codepoint] = ppic;
    yoffset[codepoint] = y;
}

static int SpaceWidthSmall = 5;
static int SpaceWidthBig = 10;

// Write text. You can override the default spacing by choosing a value for spacing
// The ' ' space character is hardcoded to be 5 or 10 pixels wide, depending on the font.
void abc8::write(pic8* pdest, int x, int y, const char* text, int spacing) {
    // Get default spacing if not specified
    if (spacing == ABC8_USE_DEFAULT_SPACING) {
        spacing = default_spacing;
    }
    const char* error_text = text;
    while (*text) {
        // Write each character
        int index = (unsigned char)*text;
        if (index == ' ') {
            // Hardcoded space width
            if (this == Pmenuabc) {
                x += SpaceWidthBig;

            } else {
                x += SpaceWidthSmall;
            }
            text++;
            continue;
        }
        if (!ppsprite[index]) {
            // Don't write missing characters (or crash if special setting is on)
            if (ThrowErrorIfMissingCodepoint) {
                ThrowErrorIfMissingCodepoint = false;
                internal_error("Missing codepoint in abc8!", error_text);
                return;
            } else {
                text++;
                continue;
            }
        }
        blit8(pdest, ppsprite[index], x, y + yoffset[index]);
        x += spacing + ppsprite[index]->getxsize();

        text++;
    }
}

// Calculate the width in pixels of the text to render
int abc8::len(const char* text, int spacing) {
    // Get default spacing if not specified
    if (spacing == ABC8_USE_DEFAULT_SPACING) {
        spacing = default_spacing;
    }
    // Calculate pixel width
    int width = 0;
    const char* error_text = text;
    while (*text) {
        int index = (unsigned char)*text;
        if (index == ' ') {
            // Hardcoded space width
            if (this == Pmenuabc) {
                width += SpaceWidthBig;
            } else {
                width += SpaceWidthSmall;
            }
            text++;
            continue;
        }
        if (!ppsprite[index]) {
            if (ThrowErrorIfMissingCodepoint) {
                ThrowErrorIfMissingCodepoint = false;
                internal_error("Missing codepoint in abc8!", error_text);
                return 0;
            } else {
                text++;
                continue;
            }
        }
        width += spacing + ppsprite[index]->getxsize();

        text++;
    }
    return width;
}

// Set default spacing between each letter (defaults to 0)
void abc8::set_spacing(int spacing) { default_spacing = spacing; }

// Write text, centered
void abc8::write_centered(pic8* pdest, int x, int y, const char* text, int spacing) {
    int width = len(text, default_spacing);
    write(pdest, x - width / 2, y, text, spacing);
}
