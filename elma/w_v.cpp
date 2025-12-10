#include "w_v.h"
#include "d_pic.h"
#include "dialog.h"
#include "edituj.h"
#include "menukep.h"
#include "qopen.h"
#include "teljes.h"
#include "w_dd.h"
#include "w_di.h"
#include "w_getdxver.h"
#include "w_high.h"
#include "w_k.h"
#include "w_s.h"
#include "all.h"

#define ERROR_MAX_LENGTH 500
static char ErrorBuffer[ERROR_MAX_LENGTH];

HINSTANCE ghInstance = 0;
HWND GhWnd = 0;
static int GameLoop = 0;
static void* Dummypvoid = nullptr;

static bool DirectDrawInitialized = false;
static DWORD DDrawVersion;
bool Reswdd = false; // TODO give this a better name when SDL is added

static bool LeftMouseDown = false;
static bool RightMouseDown = false;
static bool LeftMouseDownPrev = false;
static bool RightMouseDownPrev = false;

static bool ForceExit = false;

static double StopwatchStartTime = 0;

static bool ErrorAlreadyCalled = false;

static char szAppName[100] = "Elasto Mania";
static char szCaption[100] = "Elasto Mania";

// Forward declarations
LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam);

int CALLBACK WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpszCmdLine,
                     _In_ int CmdShow) {
    WNDCLASS wndclass;
    if (!hPrevInstance) {
        // Register parent window class:
        wndclass.style = CS_HREDRAW | CS_VREDRAW | CS_BYTEALIGNCLIENT;
        wndclass.lpfnWndProc = (WNDPROC)WndProc;
        wndclass.cbClsExtra = 0;
        wndclass.cbWndExtra = 0;
        wndclass.hInstance = hInstance;
        wndclass.hIcon = LoadIcon(hInstance, szAppName);
        wndclass.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wndclass.hbrBackground = (HBRUSH)GetStockObject(GRAY_BRUSH);
        wndclass.lpszMenuName = nullptr;
        wndclass.lpszClassName = szAppName;
        if (!RegisterClass(&wndclass)) {
            return 0;
        }
    }

    ghInstance = hInstance;

    GhWnd = CreateWindowEx(WS_EX_TOPMOST, szAppName, szCaption, WS_POPUP, 0, 0, 100, 60, nullptr, nullptr, hInstance,
                           nullptr);

    if (!GhWnd) {
        return 0;
    }

    ShowWindow(GhWnd, CmdShow);
    UpdateWindow(GhWnd);

    GameLoop = 1;

    qopen_init();
    DWORD dwDXPlatform;
    GetDXVersion(&DDrawVersion, &dwDXPlatform);
    if (DDrawVersion < 0x300) {
        external_error("You need DirectDraw 3.0 or later installed to run this game!");
    }
    di_init();
    keys_init();
    Mute = true;
    init_menu_pictures1();
    mv_check();
    ddinit();
    DirectDrawInitialized = true;
    init_menu_pictures2();
    ShowCursor(FALSE);
    menu_intro();

    internal_error("WinMain vegere erkezett!");
    Dummypvoid = &lpszCmdLine;
    return 0;
}

// Check messages and update key presses
void mv_check() {
    AppMixIntoPrimaryBuffer();
    bool first_loop = true;
    while (true) {
        if (!first_loop && GameLoop) {
            update_key_state();
            update_keypress_buffer();
            return;
        }
        first_loop = false;

        MSG msg;
        while (GameLoop == 0 || PeekMessage(&msg, nullptr, 0, 0, PM_NOREMOVE)) {
            if (!GetMessage(&msg, nullptr, 0, 0)) {
                // 0 means WM_QUIT message was sent
                exit(0);
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return;
}

// Handle windows messages
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CLOSE:
        if (!ForceExit) {
            // Exit request probably sent by user to terminate program
            if (GameLoop) {
                break;
            }
            if (InEditor && LevelChanged) {
                // Disallow exiting if unsaved changes in editor
                break;
            }
            if (DirectDrawInitialized) {
                ddfinish();
                di_finish();
            }
        }
        DestroyWindow(hWnd);
        break;
    case WM_CREATE:
        PostMessage(hWnd, WM_USER + 1000, 0, 0);
        break;
    case WM_ACTIVATEAPP:
        // Set to 1 when gaining focus, to 0 when losing focus
        GameLoop = wParam;
        // Force the editor to be redrawn
        invalidate_editor_gui_and_canvas();
        break;
    case WM_DESTROY:
        GameLoop = 0;
        PostQuitMessage(0);
        break;
    case WM_LBUTTONDOWN:
        LeftMouseDown = true;
        break;
    case WM_RBUTTONDOWN:
        RightMouseDown = true;
        break;
    case WM_LBUTTONUP:
        LeftMouseDown = false;
        break;
    case WM_RBUTTONUP:
        RightMouseDown = false;
        break;
    case WM_USER + 1000:
        // ShowCursor( FALSE );
        break;
    default:
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }
    return 0;
}

void do_exit() {
    ddfinish();
    di_finish();
    ForceExit = true;
    SendMessage(GhWnd, WM_CLOSE, 0, 0);
    while (true) {
        mv_check();
    }
}

// Get time since calling stopwatch_reset
double stopwatch_get() { return timeGetTime() * 0.182 - StopwatchStartTime; }

// Start timer
void stopwatch_reset() { StopwatchStartTime = timeGetTime() * 0.182; }

// Generic error
static void process_error(const char* text1, const char* text2, const char* text3, const char* text4) {
    FILE* h;
    if (ErrorAlreadyCalled) {
        h = fopen("error_b.txt", "wt");
    } else {
        h = fopen("error.txt", "wt");
    }
    if (h) {
        fprintf(h, "%s\n", text1);
        if (text2) {
            fprintf(h, "%s\n", text2);
        }
        if (text3) {
            fprintf(h, "%s\n", text3);
        }
        if (text4) {
            fprintf(h, "%s\n", text4);
        }
        if (ErrorAlreadyCalled) {
            fprintf(h, "Two errors while processing!\n");
        }
        fclose(h);
    }
    if (ErrorAlreadyCalled) {
        return;
    }
    ErrorAlreadyCalled = true;
    if (Reswdd) {
        // Draw the message in-game
        if (text3 && text4) {
            if (strlen(text3) + strlen(text4) < ERROR_MAX_LENGTH - 10) {
                strcpy(ErrorBuffer, text3);
                strcat(ErrorBuffer, " ");
                strcat(ErrorBuffer, text4);
                text3 = ErrorBuffer;
            }
        }
        render_error(text1, text2, text3);
        while (true) {
            int key = get_keypress();
            if (key == KEY_ESC || key == KEY_ENTER) {
                break;
            }
        }
    } else {
        // DirectDraw not yet loaded, display the error in a messagebox
        char text[200]; // TODO possible memory leak
        strcpy(text, text1);
        if (text2) {
            strcat(text, "   ");
            strcat(text, text2);
        }
        if (text3) {
            strcat(text, "   ");
            strcat(text, text3);
        }
        if (text4) {
            strcat(text, "   ");
            strcat(text, text4);
        }
        MessageBox(nullptr, text, "Message", MB_OK | MB_ICONINFORMATION);
    }
    do_exit();
}

void internal_error(const char* text1, const char* text2, const char* text3) {
    process_error("Sorry, internal error.", text1, text2, text3);
}

void external_error(const char* text1, const char* text2, const char* text3) {
    process_error(text1, text2, text3, nullptr);
}

int random_range(int divisor) { return rand() % divisor; }

void get_mouse_position(int* x, int* y) {
    POINT pos;
    GetCursorPos(&pos);
    *x = pos.x;
    *y = pos.y;
}

void set_mouse_position(int x, int y) { SetCursorPos(x, y); }

bool get_left_mouse_click() {
    mv_check();
    bool clicked = !LeftMouseDownPrev && LeftMouseDown;
    LeftMouseDownPrev = LeftMouseDown;
    return clicked;
}

bool get_right_mouse_click() {
    mv_check();
    bool clicked = !RightMouseDownPrev && RightMouseDown;
    RightMouseDownPrev = RightMouseDown;
    return clicked;
}