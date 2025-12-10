#include "w_dd.h"
#include "w_v.h"
#include "all.h"
#include "ddraw.h"

static unsigned char* SurfaceRows[SCREEN_HEIGHT];

static LPDIRECTDRAW Pdd = nullptr;                // DirectDraw object
static LPDIRECTDRAWSURFACE Pddsprimary = nullptr; // DirectDraw primary surface
static LPDIRECTDRAWSURFACE Pddsback = nullptr;    // DirectDraw back surface

static bool SurfaceLocked = false;

void ddfinish() {
    if (Pdd != nullptr) {
        if (Pddsprimary != nullptr) {
            Pddsprimary->Release();
            Pddsprimary = nullptr;
        }
        Pdd->Release();
        Pdd = nullptr;
    }
}

void ddinit() {
    // create the main DirectDraw object:
    HRESULT ddrval = DirectDrawCreate(nullptr, &Pdd, nullptr);
    if (ddrval != DD_OK) {
        internal_error("DirectDrawCreate did not succeed!");
    }

    // Get exclusive mode:
    ddrval = Pdd->SetCooperativeLevel(GhWnd, DDSCL_ALLOWREBOOT | DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN);
    if (ddrval != DD_OK) {
        // Iterate through DDERR_ codes 0-999 to see if we have a match
        for (int i = 0; i < 1000; i++) {
            if (MAKE_DDHRESULT(i) == ddrval) {
                int err = i;
                char tmp[10];
                itoa(err, tmp, 10);
                internal_error("SetCooperativeLevel did not succeed, talalt!: ", tmp);
            }
        }
        external_error("SetCooperativeLevel did not succeed!");
    }

    ddrval = Pdd->SetDisplayMode(SCREEN_WIDTH, SCREEN_HEIGHT, 8);
    if (ddrval != DD_OK) {
        // Iterate through DDERR_ codes 0-999 to see if we have a match
        for (int i = 0; i < 1000; i++) {
            if (MAKE_DDHRESULT(i) == ddrval) {
                int err = i;
                char tmp[10];
                itoa(err, tmp, 10);
                external_error("SetDisplayMode (setresdd) did not succeed!", tmp);
            }
        }
        external_error("SetDisplayMode (setresdd) did not succeed!");
    }
    Reswdd = true;

    // Create the primary surface with 2 back buffers
    DDSURFACEDESC ddsd;
    ddsd.dwSize = sizeof(ddsd);
    ddsd.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
    ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
    ddsd.dwBackBufferCount = 2;
    ddrval = Pdd->CreateSurface(&ddsd, &Pddsprimary, nullptr);
    if (ddrval != DD_OK) {
        ddsd.dwSize = sizeof(ddsd);
        ddsd.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
        ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
        ddsd.dwBackBufferCount = 1;
        ddrval = Pdd->CreateSurface(&ddsd, &Pddsprimary, nullptr);
        if (ddrval != DD_OK) {
            external_error("DDraw CreateSurface did not succeed!");
        }
    }

    DDSCAPS ddscaps;
    ddscaps.dwCaps = DDSCAPS_BACKBUFFER;
    ddrval = Pddsprimary->GetAttachedSurface(&ddscaps, &Pddsback);

    if (ddrval != DD_OK) {
        external_error("DDraw GetAttachedSurface did not succeed!");
    }
}

unsigned char** lock_backbuffer() {
    if (SurfaceLocked) {
        internal_error("lock_backbuffer SurfaceLocked!");
    }
    SurfaceLocked = true;

    bool invert_surface = true;

    DDSURFACEDESC ddsd;
    memset(&ddsd, 0, sizeof(ddsd));
    ddsd.dwSize = sizeof(ddsd);
    HRESULT ddrval;
    do {
        ddrval = Pddsback->Lock(nullptr, &ddsd, 0, nullptr);
        if (ddrval == DDERR_SURFACELOST) {
            Pddsprimary->Restore();
        }
    } while (ddrval != DD_OK);

    unsigned char* mut = (unsigned char*)ddsd.lpSurface;
    if (invert_surface) {
        // Load screen upside-down
        for (int y = 0; y < SCREEN_HEIGHT; y++) {
            SurfaceRows[SCREEN_HEIGHT - 1 - y] = mut;
            mut += ddsd.lPitch;
        }
    } else {
        // Load screen upside-up
        for (int y = 0; y < SCREEN_HEIGHT; y++) {
            SurfaceRows[y] = mut;
            mut += ddsd.lPitch;
        }
    }
    return SurfaceRows;
}

void unlock_backbuffer() {
    if (!SurfaceLocked) {
        internal_error("unlock_backbuffer !SurfaceLocked!");
    }
    SurfaceLocked = false;

    HRESULT ddrval = Pddsback->Unlock(nullptr);
    if (ddrval != DD_OK) {
        internal_error("Pddsback->Unlock did not succeed!");
    }

    ddrval = DDERR_WASSTILLDRAWING;
    while (ddrval == DDERR_WASSTILLDRAWING) {
        ddrval = Pddsprimary->Flip(nullptr, 0);
        if (ddrval == DD_OK) {
            return;
        }
        if (ddrval == DDERR_SURFACELOST) {
            ddrval = Pddsprimary->Restore();
            if (ddrval != DD_OK) {
                return;
            }
        }
    }
}

unsigned char** lock_frontbuffer() {
    if (SurfaceLocked) {
        internal_error("lock_frontbuffer SurfaceLocked!");
    }
    SurfaceLocked = true;

    bool invert_surface = false;

    DDSURFACEDESC ddsd;
    memset(&ddsd, 0, sizeof(ddsd));
    ddsd.dwSize = sizeof(ddsd);
    HRESULT ddrval = DDERR_WASSTILLDRAWING;
    while (ddrval == DDERR_WASSTILLDRAWING) {
        ddrval = Pddsprimary->Lock(nullptr, &ddsd, DDLOCK_WAIT, nullptr);
        if (ddrval == DDERR_SURFACELOST) {
            ddrval = Pddsprimary->Restore();
            if (ddrval != DD_OK) {
                for (int i = 0; i < 1000; i++) {
                    if (MAKE_DDHRESULT(i) == ddrval) {
                        int err = i;
                        char tmp[10];
                        itoa(err, tmp, 10);
                        internal_error("Pddsprimary->Restore did not succeed, talalt!: ", tmp);
                    }
                }
                internal_error("Pddsprimary->Restore did not succeed, nem talalt!");
            }
            ddrval = DDERR_WASSTILLDRAWING;
        }
    }
    if (ddrval != DD_OK) {
        for (int i = 0; i < 1000; i++) {
            if (MAKE_DDHRESULT(i) == ddrval) {
                int err = i;
                char tmp[10];
                itoa(err, tmp, 10);
                internal_error("Pddsprimary->Lock did not succeed, talalt!: ", tmp);
            }
        }
        internal_error("Pddsprimary->Lock did not succeed, nem talalt!");
    }

    unsigned char* mut = (unsigned char*)ddsd.lpSurface;
    if (invert_surface) {
        for (int y = 0; y < SCREEN_HEIGHT; y++) {
            SurfaceRows[SCREEN_HEIGHT - 1 - y] = mut;
            mut += ddsd.lPitch;
        }
    } else {
        for (int y = 0; y < SCREEN_HEIGHT; y++) {
            SurfaceRows[y] = mut;
            mut += ddsd.lPitch;
        }
    }
    return SurfaceRows;
}

void unlock_frontbuffer() {
    if (!SurfaceLocked) {
        internal_error("unlock_frontbuffer !SurfaceLocked!");
    }
    SurfaceLocked = false;

    Pddsprimary->Unlock(nullptr);
}

ddpal::ddpal(unsigned char* tomb) {
    pddpal = nullptr;

    PALETTEENTRY pe[256];
    for (int i = 0; i < 256; i++) {
        pe[i].peRed = (unsigned char)(tomb[3 * i] << 2);
        pe[i].peGreen = (unsigned char)(tomb[3 * i + 1] << 2);
        pe[i].peBlue = (unsigned char)(tomb[3 * i + 2] << 2);
    }
    HRESULT ddrval = Pdd->CreatePalette(DDPCAPS_8BIT, pe, (LPDIRECTDRAWPALETTE*)(&pddpal), nullptr);
    if (ddrval != DD_OK) {
        internal_error("CreatePalette did not succeed!");
    }
}

ddpal::~ddpal() {
    if (pddpal) {
        ((LPDIRECTDRAWPALETTE)pddpal)->Release();
    }
}

void ddpal::set() { Pddsprimary->SetPalette((LPDIRECTDRAWPALETTE)pddpal); }
