#include "w_s.h"
#include "w_high.h"
#include "w_v.h"
#include "all.h"
#include "dsound.h"

static LPDIRECTSOUND lpDirectSound = nullptr;
static LPDIRECTSOUNDBUFFER lpPrimaryBuffer = nullptr;
static int BufferBytes = 0;
static int Use16BitAudio = 0;
static int CompatibilityMode = 0;
static int DirectSoundInitialized = 0;

static int AppMixPreviousWriteCursor = 0;
static int AppMixCurrentWriteCursor = 0;
static int AppMixEndOfSoundBuffer = 0;
static int AppMixDisallowed = 0;
static int AppMixError = 0;

static int AppMixFirstTime = 1;

void ds_startmotor_compatibility();

// Initialize DirectSound
void ds_startmotor(int compatibility_mode) {
    CompatibilityMode = compatibility_mode;
    SoundSuccessfullyInitialized = false;
    Use16BitAudio = 1;

    DSBUFFERDESC dsbdesc;
    memset(&dsbdesc, 0, sizeof(DSBUFFERDESC));
    dsbdesc.dwSize = sizeof(DSBUFFERDESC);
    dsbdesc.dwFlags = DSBCAPS_PRIMARYBUFFER;
    dsbdesc.dwBufferBytes = 0;
    dsbdesc.lpwfxFormat = nullptr;

    if (!compatibility_mode && lpDirectSound->SetCooperativeLevel(GhWnd, DSSCL_WRITEPRIMARY) == DS_OK) {
        if (lpDirectSound->CreateSoundBuffer(&dsbdesc, &lpPrimaryBuffer, nullptr) == DS_OK) {
            WAVEFORMATEX wfx;
            memset(&wfx, 0, sizeof(wfx));
            wfx.wFormatTag = WAVE_FORMAT_PCM;
            wfx.nChannels = 1;
            wfx.nSamplesPerSec = 11025;
            wfx.nBlockAlign = 2;
            wfx.nAvgBytesPerSec = 11025 * 2;
            wfx.wBitsPerSample = 16;
            if (lpPrimaryBuffer->SetFormat(&wfx) != DS_OK) {
                Use16BitAudio = 0;
                memset(&wfx, 0, sizeof(wfx));
                wfx.wFormatTag = WAVE_FORMAT_PCM;
                wfx.nChannels = 1;
                wfx.nSamplesPerSec = 11025;
                wfx.nBlockAlign = 1;
                wfx.nAvgBytesPerSec = 11025;
                wfx.wBitsPerSample = 8;
                if (lpPrimaryBuffer->SetFormat(&wfx) != DS_OK) {
                    ds_startmotor_compatibility();
                    return;
                }
            }
            DSBCAPS caps;
            caps.dwSize = sizeof(caps);
            lpPrimaryBuffer->GetCaps(&caps);
            BufferBytes = caps.dwBufferBytes;
            if (lpPrimaryBuffer->Play(0, 0, DSBPLAY_LOOPING) < 0) {
                internal_error("Nem indul dorzsol startmotor-ban!");
            }
            SoundSuccessfullyInitialized = true;
            return;
        }
    } else {
        if (lpDirectSound->SetCooperativeLevel(GhWnd, DSSCL_NORMAL) != DS_OK) {
            return;
        }
    }
    ds_startmotor_compatibility();
    return;
}

// Initialize DirectSound in compatibility mode
void ds_startmotor_compatibility() {
    LPVOID lpvPtr1 = nullptr;
    DWORD dwBytes1;
    LPVOID lpvPtr2 = nullptr;
    DWORD dwBytes2;
    LPDIRECTSOUNDBUFFER lpBuffer = nullptr;

    BufferBytes = 30000;

    DSBUFFERDESC dsbdesc;
    WAVEFORMATEX wfx;

    memset(&dsbdesc, 0, sizeof(DSBUFFERDESC));
    dsbdesc.lpwfxFormat = &wfx;
    dsbdesc.dwBufferBytes = BufferBytes;
    dsbdesc.dwSize = sizeof(DSBUFFERDESC);
    dsbdesc.dwFlags = DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLDEFAULT | DSBCAPS_STATIC;

    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = 1;
    wfx.nSamplesPerSec = 11025;
    wfx.nAvgBytesPerSec = 11025 * 2;
    wfx.nBlockAlign = 2;
    wfx.wBitsPerSample = 16;
    wfx.cbSize = 0;

    if (lpDirectSound->CreateSoundBuffer(&dsbdesc, &lpBuffer, nullptr) == DS_OK) {
        if (lpBuffer->Lock(0, BufferBytes, &lpvPtr1, &dwBytes1, &lpvPtr2, &dwBytes2, 0) != DS_OK ||
            lpvPtr1 == nullptr) {
            external_error("DirectSound Lock unsuccessful!");
        };
        memset(lpvPtr1, 0, dwBytes1);
        if (lpvPtr2) {
            memset(lpvPtr2, 0, dwBytes2);
        }
        lpBuffer->Unlock(lpvPtr1, dwBytes1, lpvPtr2, dwBytes2);
        lpvPtr1 = nullptr;
        lpPrimaryBuffer = lpBuffer;
        if (lpBuffer->Play(0, 0, DSBPLAY_LOOPING) < 0) {
            external_error("DirectSound Play unsuccessful!");
        }
        SoundSuccessfullyInitialized = true;
    }
}

// Initialize DirectSound
void ds_init(int compatibility_mode) {
    if (DirectSoundInitialized) {
        internal_error("78egry78yt7");
    }
    DirectSoundInitialized = 1;
    if (!SoundSuccessfullyInitialized) {
        internal_error("7868t68t");
    }
    SoundSuccessfullyInitialized = false;
    if (DirectSoundCreate(nullptr, &lpDirectSound, nullptr) == DS_OK) {
        ds_startmotor(compatibility_mode);
    }
}

// Modified version of function AppMixIntoPrimaryBuffer from DirectX5SDK/dsound.doc
#define AppMixWriteBytes 1100
void AppMixIntoPrimaryBuffer() {
    if (!SoundSuccessfullyInitialized) {
        return;
    }

    DWORD dwCurrentPlayCursor = 0; // TODO this is not handled properly by Balazs
    DWORD dwCurrentWriteCursor = 0;
    HRESULT hr;
    if (dwCurrentPlayCursor >= AppMixWriteBytes + 180) {
        hr = lpPrimaryBuffer->GetCurrentPosition(0, &dwCurrentWriteCursor);
    } else {
        dwCurrentPlayCursor = 0;
        hr = lpPrimaryBuffer->GetCurrentPosition(&dwCurrentPlayCursor, &dwCurrentWriteCursor);
    }
    if (hr != DS_OK) {
        AppMixError = 1;
        return;
    }
    if (AppMixDisallowed) {
        internal_error("Itt van hangban!");
    }

    int wraparound = 0;
    if (AppMixFirstTime) {
        AppMixFirstTime = 0;
        AppMixPreviousWriteCursor = 0;
        AppMixCurrentWriteCursor = AppMixWriteBytes;
        AppMixEndOfSoundBuffer = 0;
    } else {
        if (AppMixEndOfSoundBuffer) {
            if (dwCurrentWriteCursor < (unsigned int)AppMixPreviousWriteCursor) {
                if (dwCurrentWriteCursor >= (unsigned int)AppMixCurrentWriteCursor) {
                    // Cursor did not go to predicted position! Error
                    return;
                }
            }
            wraparound = 1;
        } else {
            if (dwCurrentWriteCursor < (unsigned int)AppMixPreviousWriteCursor) {
                // We haven't wrapped around yet but write cursor went backwards! Error
                return;
            }
        }
    }
    if (!wraparound && dwCurrentWriteCursor >= (unsigned int)AppMixCurrentWriteCursor) {
        // Cursor did not go to predicted position! Error
        return;
    }

    // Obtain write pointer.
    LPVOID lpvPtr1;
    DWORD dwBytes1;
    LPVOID lpvPtr2;
    DWORD dwBytes2;
    hr = lpPrimaryBuffer->Lock(AppMixCurrentWriteCursor, AppMixWriteBytes, &lpvPtr1, &dwBytes1, &lpvPtr2, &dwBytes2, 0);
    if (hr == DSERR_BUFFERLOST) {
        // If DSERR_BUFFERLOST is returned, restore and retry lock.
        lpPrimaryBuffer->Restore();
        hr = lpPrimaryBuffer->Lock(AppMixCurrentWriteCursor, AppMixWriteBytes, &lpvPtr1, &dwBytes1, &lpvPtr2, &dwBytes2,
                                   0);
    }
    if (hr != DS_OK) {
        external_error("AppMixIntoPrimaryBuffer-ben nem lockolt!");
        return;
    }
    // Mix data into the returned pointers.
    CustomMixer(lpvPtr1, dwBytes1, lpvPtr2, dwBytes2, Use16BitAudio);
    // Release the data back to DirectSound.
    lpPrimaryBuffer->Unlock(lpvPtr1, dwBytes1, lpvPtr2, dwBytes2);

    AppMixEndOfSoundBuffer = 0;
    AppMixPreviousWriteCursor += AppMixWriteBytes;
    AppMixCurrentWriteCursor += AppMixWriteBytes;
    if (AppMixPreviousWriteCursor >= BufferBytes) {
        AppMixPreviousWriteCursor -= BufferBytes;
    }
    if (AppMixCurrentWriteCursor >= BufferBytes) {
        AppMixCurrentWriteCursor -= BufferBytes;
        AppMixEndOfSoundBuffer = 1;
    }
}

// Erase all sound data from the sound buffer
void nullazhangot() {
    if (!SoundSuccessfullyInitialized) {
        return;
    }
    LPVOID lpvPtr1;
    DWORD dwBytes1;
    LPVOID lpvPtr2;
    DWORD dwBytes2;
    HRESULT hr = lpPrimaryBuffer->Lock(0, BufferBytes, &lpvPtr1, &dwBytes1, &lpvPtr2, &dwBytes2, 0);
    if (hr == DSERR_BUFFERLOST) {
        // If DSERR_BUFFERLOST is returned, restore and retry lock.
        lpPrimaryBuffer->Restore();
        hr = lpPrimaryBuffer->Lock(AppMixCurrentWriteCursor, BufferBytes, &lpvPtr1, &dwBytes1, &lpvPtr2, &dwBytes2, 0);
    }
    if (hr >= DS_OK) {
        int val = Use16BitAudio ? 0 : 0x80; // TODO - shouldn't it be (char)0x00 and (short)0x8000? Close enough I guess
        if (lpvPtr1) {
            memset(lpvPtr1, val, dwBytes1);
        }
        if (lpvPtr2) {
            memset(lpvPtr2, val, dwBytes2);
        }
        lpPrimaryBuffer->Unlock(lpvPtr1, dwBytes1, lpvPtr2, dwBytes2);
    }
}