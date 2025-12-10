#include "w_di.h"
#include "state.h"
#include "w_k.h"
#include "w_v.h"
#include "all.h"
#include "dinput.h"

LPDIRECTINPUT g_pdi = nullptr;
LPDIRECTINPUTDEVICE g_pkeyboard = nullptr;

void di_init() {
    HRESULT ddrval = DirectInputCreate(ghInstance, 0x300, &g_pdi, 0);
    if (ddrval < 0) {
        external_error("Could not create DirectInput!");
    }
    ddrval = g_pdi->CreateDevice(GUID_SysKeyboard, &g_pkeyboard, nullptr);
    if (ddrval < 0) {
        external_error("Could not create DirectInput Device!");
    }
    ddrval = g_pkeyboard->SetDataFormat(&c_dfDIKeyboard);
    if (ddrval < 0) {
        external_error("Could not set data format for DirectInput!");
    }
    ddrval = g_pkeyboard->SetCooperativeLevel(GhWnd, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND);
    if (ddrval < 0) {
        external_error("Could not set cooperative level for DirectInput!");
    }
}

void di_finish() {
    if (g_pkeyboard) {
        g_pkeyboard->Unacquire();
        g_pkeyboard->Release();
        g_pkeyboard = nullptr;
    }
    if (g_pdi) {
        g_pdi->Release();
        g_pdi = nullptr;
    }
}

// Get new key presses
void refreshDI(char* Tomb) {
    if (!g_pkeyboard) {
        internal_error("refreshDI-ben !g_pKeyboard!");
    }
    HRESULT ddrval = g_pkeyboard->GetDeviceState(MAX_KEYCODE, Tomb);
    if (ddrval == DIERR_INPUTLOST || ddrval == DIERR_NOTACQUIRED) {
        g_pkeyboard->Acquire();
        g_pkeyboard->GetDeviceState(MAX_KEYCODE, Tomb);
    }
}