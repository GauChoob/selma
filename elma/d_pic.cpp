#include "d_pic.h"
#include "pic8.h"
#include "w_v.h"
#include "w_dd.h"
#include "all.h"

// DOS(?) Pic - Interface between pic8 and drawing API

static bool BackBufferLocked = false;
static bool FrontBufferLocked = false;
static pic8* LockBuffer = 0;

// Get a pic8 representing the back buffer
pic8* lock_backbuffer_pic() {
    if (BackBufferLocked || FrontBufferLocked) {
        internal_error("lbb_p lock!");
    }

    BackBufferLocked = true;

    if (!LockBuffer) {
        LockBuffer = new pic8(10, 10); // Dummy picture
        LockBuffer->xsize = SCREEN_WIDTH;
        LockBuffer->ysize = SCREEN_HEIGHT;
        LockBuffer->rows = nullptr;
    }

    LockBuffer->rows = lock_backbuffer();
    return LockBuffer;
}

void unlock_backbuffer_pic() {
    if (!BackBufferLocked || FrontBufferLocked) {
        internal_error("ulbb_p lock!");
    }
    BackBufferLocked = false;
    unlock_backbuffer();
    LockBuffer->rows = nullptr;
    return;
}

// Lock front buffer (draw using ppixel_front)
void lock_frontbuffer_pic() {
    if (FrontBufferLocked || BackBufferLocked) {
        internal_error("lfb_pw lock!");
    }

    FrontBufferLocked = true;

    if (!LockBuffer) {
        LockBuffer = new pic8(10, 10); // Dummy picture
        LockBuffer->xsize = SCREEN_WIDTH;
        LockBuffer->ysize = SCREEN_HEIGHT;
        LockBuffer->rows = nullptr;
    }

    // DirectDraw front buffer
    LockBuffer->rows = lock_frontbuffer();
    return;
}

void unlock_frontbuffer_pic() {
    if (!FrontBufferLocked || BackBufferLocked) {
        internal_error("ulfb_pw lock!");
    }
    FrontBufferLocked = false;
    unlock_frontbuffer();
}

// Draw a pixel on the front buffer
void ppixel_front(int x, int y, unsigned char index) {
    if (!FrontBufferLocked) {
        internal_error("ppixel_front");
    }
    LockBuffer->ppixel(x, y, index);
}

// Display a pic to screen
void blit_front(pic8* ppic) {
    lock_frontbuffer_pic();
    blit8(LockBuffer, ppic);
    unlock_frontbuffer_pic();
}

// Display a pic to screen
void blit_front(pic8* ppic, int x1, int y1, int x2, int y2) {
    lock_frontbuffer_pic();
    blit8(LockBuffer, ppic, x1, y1, x1, y1, x2, y2);
    unlock_frontbuffer_pic();
}
