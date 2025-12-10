#include "kiskep.h"
#include "pic8.h"
#include "w_v.h"
#include "all.h"

affine_pic::affine_pic(const char* pic8_name, pic8* ppic) {
    pixels = nullptr;
    if (!ppic) {
        ppic = new pic8(pic8_name);
    }

    transparency = ppic->gpixel(0, 0);

    xsize = ppic->getxsize();
    ysize = ppic->getysize();
    if (xsize > 255 || ysize > 255) {
        internal_error("affine_pic size > 255!");
    }
    length = ysize * 256;
    pixels = new unsigned char[unsigned(length)];
    if (!pixels) {
        external_error("memory!");
    }
    for (int y = 0; y < ysize; y++) {
        memcpy(&pixels[y * 256], ppic->rows[y], xsize);
        memset(&pixels[y * 256 + xsize], 0, 256 - xsize);
    }

    delete ppic;
}

affine_pic::~affine_pic() {
    if (pixels) {
        delete pixels;
    }
}
