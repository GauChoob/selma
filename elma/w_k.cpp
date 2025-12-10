#include "w_k.h"
#include "state.h"
#include "w_v.h"
#include "all.h"
#include "dinput.h"

static int KeypressBufferMaxSize = 30;
static int* KeypressBuffer = nullptr;
static int KeypressBufferCurrentLength = 0;

static char* KeysDown1 = nullptr;
static char* KeysDown2 = nullptr;
static bool UseKeysDown2 = true;

static int* DikToAscii = nullptr;

// Map DIK codes to ascii (+ a few extra codepoints for special keys)
static void keys_init_conversion_table() {
    DikToAscii = new int[MAX_KEYCODE + 4];
    for (DIK_Code i = 0; i < MAX_KEYCODE; i++) {
        DikToAscii[i] = 0;
    }
    DikToAscii[DIK_1] = '1';
    DikToAscii[DIK_2] = '2';
    DikToAscii[DIK_3] = '3';
    DikToAscii[DIK_4] = '4';
    DikToAscii[DIK_5] = '5';
    DikToAscii[DIK_6] = '6';
    DikToAscii[DIK_7] = '7';
    DikToAscii[DIK_8] = '8';
    DikToAscii[DIK_9] = '9';
    DikToAscii[DIK_0] = '0';

    DikToAscii[DIK_A] = 'a';
    DikToAscii[DIK_B] = 'b';
    DikToAscii[DIK_C] = 'c';
    DikToAscii[DIK_D] = 'd';
    DikToAscii[DIK_E] = 'e';
    DikToAscii[DIK_F] = 'f';
    DikToAscii[DIK_G] = 'g';
    DikToAscii[DIK_H] = 'h';
    DikToAscii[DIK_I] = 'i';
    DikToAscii[DIK_J] = 'j';
    DikToAscii[DIK_K] = 'k';
    DikToAscii[DIK_L] = 'l';
    DikToAscii[DIK_M] = 'm';
    DikToAscii[DIK_N] = 'n';
    DikToAscii[DIK_O] = 'o';
    DikToAscii[DIK_P] = 'p';
    DikToAscii[DIK_Q] = 'q';
    DikToAscii[DIK_R] = 'r';
    DikToAscii[DIK_S] = 's';
    DikToAscii[DIK_T] = 't';
    DikToAscii[DIK_U] = 'u';
    DikToAscii[DIK_V] = 'v';
    DikToAscii[DIK_W] = 'w';
    DikToAscii[DIK_X] = 'x';
    DikToAscii[DIK_Y] = 'y';
    DikToAscii[DIK_Z] = 'z';

    DikToAscii[DIK_SPACE] = ' ';

    DikToAscii[DIK_PERIOD] = '.';

    DikToAscii[DIK_ESCAPE] = KEY_ESC;

    DikToAscii[DIK_RETURN] = KEY_ENTER;
    DikToAscii[DIK_NUMPADENTER] = KEY_ENTER;

    DikToAscii[DIK_UP] = KEY_UP;
    DikToAscii[DIK_NUMPAD8] = KEY_UP;

    DikToAscii[DIK_DOWN] = KEY_DOWN;
    DikToAscii[DIK_NUMPAD2] = KEY_DOWN;

    DikToAscii[DIK_LEFT] = KEY_LEFT;
    DikToAscii[DIK_NUMPAD4] = KEY_LEFT;

    DikToAscii[DIK_RIGHT] = KEY_RIGHT;
    DikToAscii[DIK_NUMPAD6] = KEY_RIGHT;

    DikToAscii[DIK_PRIOR] = KEY_PGUP;
    DikToAscii[DIK_NUMPAD9] = KEY_PGUP;

    DikToAscii[DIK_NEXT] = KEY_PGDOWN;
    DikToAscii[DIK_NUMPAD3] = KEY_PGDOWN;

    DikToAscii[DIK_DELETE] = KEY_DEL;
    DikToAscii[DIK_DECIMAL] = KEY_DEL;

    DikToAscii[DIK_BACK] = KEY_BACKSPACE;

    DikToAscii[DIK_MINUS] = KEY_LEFT;
    DikToAscii[DIK_SUBTRACT] = KEY_LEFT;

    DikToAscii[DIK_EQUALS] = KEY_RIGHT;
    DikToAscii[DIK_ADD] = KEY_RIGHT;
    return;
}

void keys_init() {
    if (KeypressBuffer) {
        internal_error("keys_init KeypressBuffer already initialized!");
    }

    KeysDown1 = new char[MAX_KEYCODE];
    KeysDown2 = new char[MAX_KEYCODE];
    if (!KeysDown1 || !KeysDown2) {
        internal_error("memory keys_init!");
    }
    for (int i = 0; i < MAX_KEYCODE; i++) {
        KeysDown2[i] = 0;
        KeysDown1[i] = 0;
    }

    KeypressBuffer = new int[KeypressBufferMaxSize];
    if (!KeypressBuffer) {
        internal_error("memory keys_init!");
    }
    KeypressBufferCurrentLength = 0;
    UseKeysDown2 = true;
    keys_init_conversion_table();
}

// Return the next character in the keypress buffer
int get_keypress() {
    while (true) {
        mv_check();
        if (KeypressBufferCurrentLength > 0) {
            int c = KeypressBuffer[0];
            for (int i = 0; i < KeypressBufferCurrentLength - 1; i++) {
                KeypressBuffer[i] = KeypressBuffer[i + 1];
            }
            KeypressBufferCurrentLength--;
            return c;
        }
    }
}

// Empty the keypress buffer
void empty_keypress_buffer() {
    mv_check();
    KeypressBufferCurrentLength = 0;
}

// Return 1 if we have keys in the keypress buffer
bool keypress_in_buffer() {
    mv_check();
    if (KeypressBufferCurrentLength > 0) {
        return true;
    } else {
        return false;
    }
}

// Return 1 if the key is held down
bool is_key_down(DIK_Code keycode) {
    if (keycode >= 0 && keycode < MAX_KEYCODE) {
        char key_state;
        if (UseKeysDown2) {
            key_state = KeysDown2[keycode];
            return key_state;
        } else {
            key_state = KeysDown1[keycode];
            return key_state;
        }
    }
    internal_error("is_key_down keycode out of range!");
    return false;
}

// Update the keys currently being pressed
void update_key_state() {
    if (!KeypressBuffer) {
        internal_error("update_key_state !KeypressBuffer!");
    }
    if (UseKeysDown2) {
        refreshDI(KeysDown1);
    } else {
        refreshDI(KeysDown2);
    }
    UseKeysDown2 = !UseKeysDown2;
    return;
}

// Update the keypress buffer by adding new keys. Only the keys in DikToAscii are added
void update_keypress_buffer() {
    char* PreviousKeysDown;
    char* CurrentKeysDown;
    if (UseKeysDown2) {
        PreviousKeysDown = KeysDown1;
        CurrentKeysDown = KeysDown2;
    } else {
        PreviousKeysDown = KeysDown2;
        CurrentKeysDown = KeysDown1;
    }
    for (DIK_Code i = 0; i < MAX_KEYCODE; i++) {
        if (!PreviousKeysDown[i] && CurrentKeysDown[i]) {
            int ascii = DikToAscii[i];
            if (ascii) {
                if (KeypressBufferCurrentLength < KeypressBufferMaxSize) {
                    int ascii_uppercase = ascii;
                    if (ascii >= 'a' && ascii <= 'z') {
                        if (CurrentKeysDown[DIK_LSHIFT] || CurrentKeysDown[DIK_RSHIFT]) {
                            ascii_uppercase = ascii + (char)('A' - 'a');
                        }
                    }
                    KeypressBuffer[KeypressBufferCurrentLength] = ascii_uppercase;
                    KeypressBufferCurrentLength++;
                }
            }
        }
    }
}

// Return one if Ctrl+Alt is held down
bool is_ctrl_alt_pressed() {
    if (is_key_down(DIK_LALT) && is_key_down(DIK_LCONTROL)) {
        return true;
    }
    return false;
}

// Reset controls to default
void default_controls(state* pstate) {
    pstate->keys1.gas = DIK_UP;
    pstate->keys1.brake = DIK_DOWN;
    pstate->keys1.right_volt = DIK_RIGHT;
    pstate->keys1.left_volt = DIK_LEFT;
    pstate->keys1.turn = DIK_SPACE;
    pstate->keys1.toggle_minimap = DIK_V;
    pstate->keys1.toggle_time = DIK_T;
    pstate->keys1.toggle_visibility = DIK_1;
    pstate->keys2.gas = DIK_NUMPAD5;
    pstate->keys2.brake = DIK_NUMPAD2;
    pstate->keys2.right_volt = DIK_NUMPAD3;
    pstate->keys2.left_volt = DIK_NUMPAD1;
    pstate->keys2.turn = DIK_NUMPAD0;
    pstate->keys2.toggle_minimap = DIK_B;
    pstate->keys2.toggle_time = DIK_Y;
    pstate->keys2.toggle_visibility = DIK_2;
    pstate->key_increase_screen_size = DIK_EQUALS;
    pstate->key_decrease_screen_size = DIK_MINUS;
    pstate->key_snapshot = DIK_I;
}

const char* dik_to_text(DIK_Code key) {
    switch (key) {
    case DIK_1:
        return "1";
    case DIK_2:
        return "2";
    case DIK_3:
        return "3";
    case DIK_4:
        return "4";
    case DIK_5:
        return "5";
    case DIK_6:
        return "6";
    case DIK_7:
        return "7";
    case DIK_8:
        return "8";
    case DIK_9:
        return "9";
    case DIK_0:
        return "0";
    case DIK_MINUS:
        return "-";
    case DIK_EQUALS:
        return "=";
    case DIK_BACKSPACE:
        return "<-";
    case DIK_TAB:
        return "TAB";
    case DIK_Q:
        return "Q";
    case DIK_W:
        return "W";
    case DIK_E:
        return "E";
    case DIK_R:
        return "R";
    case DIK_T:
        return "T";
    case DIK_Y:
        return "Y";
    case DIK_U:
        return "U";
    case DIK_I:
        return "I";
    case DIK_O:
        return "O";
    case DIK_P:
        return "P";
    case DIK_LBRACKET:
        return "[";
    case DIK_RBRACKET:
        return "]";
    case DIK_RETURN:
        return "ENTER";
    case DIK_LCONTROL:
        return "LEFT CTRL";
    case DIK_A:
        return "A";
    case DIK_S:
        return "S";
    case DIK_D:
        return "D";
    case DIK_F:
        return "F";
    case DIK_G:
        return "G";
    case DIK_H:
        return "H";
    case DIK_J:
        return "J";
    case DIK_K:
        return "K";
    case DIK_L:
        return "L";
    case DIK_SEMICOLON:
        return ";";
    case DIK_APOSTROPHE:
        return "\"";
    case DIK_GRAVE:
        return "`";
    case DIK_LSHIFT:
        return "LEFT SHIFT";
    case DIK_BACKSLASH:
        return "\\";
    case DIK_Z:
        return "Z";
    case DIK_X:
        return "X";
    case DIK_C:
        return "C";
    case DIK_V:
        return "V";
    case DIK_B:
        return "B";
    case DIK_N:
        return "N";
    case DIK_M:
        return "M";
    case DIK_COMMA:
        return ",";
    case DIK_PERIOD:
        return ".";
    case DIK_SLASH:
        return "SLASH";
    case DIK_RSHIFT:
        return "RIGHT SHIFT";
    case DIK_MULTIPLY:
        return "PAD_*";
    case DIK_LALT:
        return "LEFT ALT";
    case DIK_SPACE:
        return "SPACEBAR";
    case DIK_CAPSLOCK:
        return "CAPS LOCK";
    case DIK_F1:
        return "F1";
    case DIK_F2:
        return "F2";
    case DIK_F3:
        return "F3";
    case DIK_F4:
        return "F4";
    case DIK_F5:
        return "F5";
    case DIK_F6:
        return "F6";
    case DIK_F7:
        return "F7";
    case DIK_F8:
        return "F8";
    case DIK_F9:
        return "F9";
    case DIK_F10:
        return "F10";
    case DIK_NUMLOCK:
        return "NUM LOCK";
    case DIK_SCROLL:
        return "SCROLL LOCK";
    case DIK_NUMPAD7:
        return "PAD_HOME";
    case DIK_NUMPAD8:
        return "PAD_UP";
    case DIK_NUMPAD9:
        return "PAD_PGUP";
    case DIK_SUBTRACT:
        return "PAD_-";
    case DIK_NUMPAD4:
        return "PAD_LEFT";
    case DIK_NUMPAD5:
        return "PAD_5";
    case DIK_NUMPAD6:
        return "PAD_RIGHT";
    case DIK_ADD:
        return "PAD_+";
    case DIK_NUMPAD1:
        return "PAD_END";
    case DIK_NUMPAD2:
        return "PAD_DOWN";
    case DIK_NUMPAD3:
        return "PAD_PGDOWN";
    case DIK_NUMPAD0:
        return "PAD_INS";
    case DIK_DECIMAL:
        return "PAD_DEL";
    case DIK_F11:
        return "F11";
    case DIK_F12:
        return "F12";
    case DIK_F13:
        return "F13";
    case DIK_F14:
        return "F14";
    case DIK_F15:
        return "F15";
    case DIK_KANA:
        return "KANA";
    case DIK_CONVERT:
        return "CONVERT";
    case DIK_NOCONVERT:
        return "NOCONVERT";
    case DIK_YEN:
        return "YEN";
    case DIK_NUMPADEQUALS:
        return "PAD_=";
    case DIK_CIRCUMFLEX:
        return "CIRCUMFLEX";
    case DIK_AT:
        return "AT";
    case DIK_COLON:
        return "COLON";
    case DIK_UNDERLINE:
        return "UNDERLINE";
    case DIK_KANJI:
        return "KANJI";
    case DIK_STOP:
        return "STOP";
    case DIK_AX:
        return "AX";
    case DIK_UNLABELED:
        return "UNLABELED";
    case DIK_NUMPADENTER:
        return "PAD_ENTER";
    case DIK_RCONTROL:
        return "RIGHT CTRL";
    case DIK_NUMPADCOMMA:
        return "COMMA";
    case DIK_DIVIDE:
        return "PAD_/";
    case DIK_SYSRQ:
        return "SYSRQ";
    case DIK_RALT:
        return "RIGHT ALT";
    case DIK_HOME:
        return "HOME";
    case DIK_UP:
        return "UP ARROW";
    case DIK_PRIOR:
        return "PAGEUP";
    case DIK_LEFT:
        return "LEFT ARROW";
    case DIK_RIGHT:
        return "RIGHT ARROW";
    case DIK_END:
        return "END";
    case DIK_DOWN:
        return "DOWN ARROW";
    case DIK_NEXT:
        return "PAGE DOWN";
    case DIK_INSERT:
        return "INS";
    case DIK_DELETE:
        return "DEL";
    case DIK_LWIN:
        return "LEFT WIN";
    case DIK_RWIN:
        return "RIGHT WIN";
    case DIK_APPS:
        return "APPLICATION";
    default:
        return nullptr;
    }
}