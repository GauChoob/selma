#include "menukep.h"
#include "abc8.h"
#include "anim.h"
#include "d_pic.h"
#include "golyok.h"
#include "golyutk.h"
#include "kiraj320.h"
#include "pic8.h"
#include "state.h"
#include "w_dd.h"
#include "w_v.h"
#include "all.h"

// Menu graphics

#define MENU_MAX_LINES 29

#define HELMET_X_OFFSET 20 // Red helmet x offset
#define HELMET_Y_OFFSET 7  // Red helmet y offset

// Screen buffers
pic8* BufferMain; // Menu image
pic8* BufferBall; // Menu image, when a ball is there
pic8* Tmpbuffer;

// Assets
pic8* BackgroundTileMain; // Background tile with Elastomania text
pic8* BackgroundTileBall; // Background tile with Elastomania text, when a ball is there
pic8* Pintro;
abc8* Pmenuabc;
anim* Phelmet; // Red helmet
ddpal* Pmenupal;

// Intro animation variables
static int ScrollingAnimationY;
static unsigned char* GreenRow;
static unsigned char* BlackRow;
#define GREEN_ROW_PALETTE_ID 0xF8
static unsigned char BlackRowPaletteId = BLACK_ROW_PALETTE_ID;

static bool IntroScrollAnimation = true;
static double BallsStartTime;
static double BallsPrevTime;
static bool FirstIntroScrollRender = true;
static double IntroScrollStartTime;

#define ERROR_MAX_ROWS 10
#define ERROR_ROW_MAX_LENGTH 34
static char HibaTextBuffer[ERROR_MAX_ROWS][ERROR_ROW_MAX_LENGTH + 4];

// Before DirectDraw
void init_menu_pictures1() {
    if (BufferMain) {
        internal_error("init_menu_pictures1 already has BufferMain!");
    }
    BufferMain = new pic8(SCREEN_WIDTH, SCREEN_HEIGHT);
    BufferBall = new pic8(SCREEN_WIDTH, SCREEN_HEIGHT);

    BackgroundTileMain = new pic8("szoveg1.pcx");
    BackgroundTileBall = new pic8("szoveg2.pcx");

    Pmenuabc = new abc8("menu.abc");
    Pmenuabc->set_spacing(2);

    pic8* ppic = new pic8("sisak.pcx");
    flip_pic(ppic);
    Phelmet = new anim(ppic, "sisak.pcx");
    delete ppic;
    Phelmet->make_helmet();

    balls_init();
}

// After DirectDraw
// TODO: merge init_menu_pictures1 and init_menu_pictures2 once SDL is merged in
void init_menu_pictures2() {
    if (Pmenupal) {
        internal_error("init_menu_pictures2 already has Pmenupal!");
    }
    pcxtopal("intro.pcx", &Pmenupal);
}

// Menu class
menu::menu() {
    helmet_y = -100;
    helmet_x = -100;
    linecount = 0;
    cache_valid = false;
    lines = new text_line[MENU_MAX_LINES + 1];
    if (!lines) {
        internal_error("Memoria!");
    }
}

menu::~menu() {
    if (!lines) {
        internal_error("menu::~menu !lines!");
    }
    delete[] lines;
    lines = nullptr;
}

// Add a line of text to render
void menu::add_line(const char* text, int x, int y) {
    if (strlen(text) > LINE_MAX_LENGTH) {
        internal_error("menu::add_line strlen(text) > LINE_MAX_LENGTH");
    }
    if (linecount >= MENU_MAX_LINES) {
        internal_error("menu::add_line linecount >= MENU_MAX_LINES");
    }

    strcpy(lines[linecount].text, text);
    lines[linecount].x = x;
    lines[linecount].y = y;

    cache_valid = false;

    linecount++;
}

// Add a line of text to render, centered
void menu::add_line_centered(const char* text, int x, int y) { add_line(text, x - Pmenuabc->len(text) / 2, y); }

// Set red helmet position
void menu::set_helmet(int x, int y) {
    helmet_x = x;
    helmet_y = y;
}

void menu::clear() {
    linecount = 0;
    cache_valid = false;
}

// Draw the menu
void menu::render(bool skip_balls) {
    if (!Tmpbuffer) {
        Tmpbuffer = new pic8(SCREEN_WIDTH, SCREEN_HEIGHT);
    }

    if (IntroScrollAnimation && !Pintro) {
        IntroScrollAnimation = false;
    }

    // Render the static menu if cache invalid and we aren't doing the intro scrolling animation
    if (cache_valid == false && IntroScrollAnimation == false) {
        cache_valid = true;

        // Tile background vertically
        int y = -47;
        int x1 = 0;
        while (y < SCREEN_HEIGHT) {
            int x = x1;
            x1 = x + 110; // Each row is shifted by 110
            while (x > 0) {
                x -= BackgroundTileMain->getxsize();
            }

            // Tile background horizontally
            while (x < SCREEN_WIDTH) {
                blit8(BufferMain, BackgroundTileMain, x, y);
                blit8(BufferBall, BackgroundTileBall, x, y);
                x += BackgroundTileMain->getxsize();
            }
            y += BackgroundTileMain->getysize();
        }

        // Render text
        for (int i = 0; i < linecount; i++) {
            Pmenuabc->write(BufferMain, lines[i].x, lines[i].y, lines[i].text);
            Pmenuabc->write(BufferBall, lines[i].x, lines[i].y, lines[i].text);
        }
    }

    // 2) Intro scrolling animation handling
    double time = stopwatch_get();
    if (IntroScrollAnimation) {
        Pmenupal->set();

        // Keep rendering intro scrolling animation until it finishes
        while (true) {
            if (!render_intro_scrolling(time)) {
                // Finished
                break;
            }
            time = stopwatch_get();
            BallsStartTime = time;
            IntroScrollAnimation = false;
        }
        IntroScrollAnimation = false;
        BallsPrevTime = time;
        return;
    }

    // 3) Compute elapsed time delta for ball animation smoothing
    double dt;
    if (BallsStartTime + 10.0 > time) {
        // The ball will only start moving about 55 milliseconds after the scrolling animation is done
        dt = 1e-13;
    } else {
        // Computer elapsed time
        dt = time - BallsPrevTime;
        BallsStartTime = -100.0;
    }
    BallsPrevTime = time;
    if (dt < 0.0) {
        dt = 0.001;
    }
    dt = (dt * 3.6);
    if (dt > 100.0) {
        // Cap max time
        dt = 100.0;
    }
    balls_simulate(dt);

    // Render screen
    blit8(Tmpbuffer, BufferMain, 0, 0);

    // 5) Draw animated balls if allowed
    for (int i = 0; i < BallCount; i++) {
        if (skip_balls) {
            break;
        }
        if (!State->animatedmenus) {
            break;
        }
        // Draw big circle
        render_balls(Balls[i].current_r, Balls[i].radius, BufferBall);
        // Draw two inner circles
        double rotation = Balls[i].current_rotation;
        vect2 small_offset(cos(rotation) * Balls[i].radius * 0.5, sin(rotation) * Balls[i].radius * 0.5);
        render_balls(Balls[i].current_r + small_offset, Balls[i].radius * 0.25, BufferMain);
        render_balls(Balls[i].current_r - small_offset, Balls[i].radius * 0.25, BufferMain);
    }

    // 6) Draw helmet
    if (!skip_balls) {
        pic8* pframe;
        if (State->animatedmenus) {
            pframe = Phelmet->get_frame_by_time(time * 0.0024);
        } else {
            pframe = Phelmet->get_frame_by_index(25);
        }
        blit8(Tmpbuffer, pframe, helmet_x - HELMET_X_OFFSET, helmet_y - HELMET_Y_OFFSET);
    }

    // 7) Present the composed Tmpbuffer to the front screen
    blit_front(Tmpbuffer);
}

// Draw balls
void render_balls(vect2 g, double r, pic8* ppic_src) {
    // Solid colors used to render balls in the top half of the screen during the scrolling intro animation
    if (!GreenRow) {
        GreenRow = new unsigned char[SCREEN_WIDTH];
        BlackRow = new unsigned char[SCREEN_WIDTH];

        for (int i = 0; i < SCREEN_WIDTH; i++) {
            GreenRow[i] = GREEN_ROW_PALETTE_ID;
            BlackRow[i] = BlackRowPaletteId;
        }
    }

    // Draw from the bottom to top of circle
    for (int y = (int)(g.y - r); y < g.y + r; y++) {
        if (y < 0 || y >= SCREEN_HEIGHT) {
            continue;
        }

        // For each row, determine the width we need to draw
        // Circle equation is (x - center.x)^2 + (y - center.y)^2 = radius^2
        // Rearranging: (x - center.x)^2 = radius^2 - (y - center.y)^2
        // Rearranging: dx^2 = r^2 - dy^2
        // Rearranging: dx = sqrt(r^2 - dy^2)
        double dy = y - g.y;
        double dx_squared = r * r - dy * dy;
        if (dx_squared < 0.5) {
            continue;
        }

        double dx = sqrt(dx_squared);
        int x1 = (int)(g.x - dx);
        int x2 = (int)(g.x + dx);

        // Clip horizontally to the screen
        if (x1 < 0) {
            x1 = 0;
        }
        if (x1 > SCREEN_WIDTH - 1) {
            x1 = SCREEN_WIDTH - 1;
        }
        if (x2 < 0) {
            x2 = 0;
        }
        if (x2 > SCREEN_WIDTH - 1) {
            x2 = SCREEN_WIDTH - 1;
        }

        if (x1 >= x2) {
            continue;
        }

        // Determine copy destination
        unsigned char* pdest = Tmpbuffer->rows[y] + x1;
        // Determine copy source
        unsigned char* psrc;
        if (y < ScrollingAnimationY) {
            // Top of scrolling intro animation. Use solid colors
            if (ppic_src == BufferBall) {
                // Draw circle with green color
                psrc = GreenRow;
            } else {
                // Draw small circle within circle with black color
                psrc = BlackRow;
            }
        } else {
            // Draw from the provided buffer image
            psrc = ppic_src->rows[y] + x1;
        }
        memcpy(pdest, psrc, x2 - x1 + 1);
    }
}

// Do the fancy intro scrolling effect. Return 1 if not done yet
// TODO maybe check for Enter button to skip?
int menu::render_intro_scrolling(double time) {
    // First time setup
    if (FirstIntroScrollRender) {
        balls_simulate(0.000000001);
        FirstIntroScrollRender = false;
        IntroScrollStartTime = time;

        // Tile background vertically
        int y = -47;
        int x1 = 0;
        while (y < SCREEN_HEIGHT) {
            int x = x1;
            x1 = x + 110; // Each row is shifted by 110
            while (x > 0) {
                x -= BackgroundTileMain->getxsize();
            }

            // Tile background horizontally
            while (x < SCREEN_WIDTH) {
                blit8(BufferMain, BackgroundTileMain, x, y);
                blit8(BufferBall, BackgroundTileBall, x, y);
                x += BackgroundTileMain->getxsize();
            }
            y += BackgroundTileMain->getysize();
        }
        Tmpbuffer->fill_box(BlackRowPaletteId);
        blit8(Tmpbuffer, BufferMain);

        // Initially unscrolled
        ScrollingAnimationY = 0;
        int negative_y1 = 0;

        // Draw the first frame
        for (int i = 0; i < BallCount; i++) {
            if (!State->animatedmenus) {
                break;
            }
            // Draw big circle
            Balls[i].current_r.y += negative_y1;
            render_balls(Balls[i].current_r, Balls[i].radius, BufferBall);
            // Draw two inner circles
            double rotation = Balls[i].current_rotation;
            vect2 small_offset(cos(rotation) * Balls[i].radius * 0.5, sin(rotation) * Balls[i].radius * 0.5);
            render_balls(Balls[i].current_r + small_offset, Balls[i].radius * 0.25, BufferMain);
            render_balls(Balls[i].current_r - small_offset, Balls[i].radius * 0.25, BufferMain);
            Balls[i].current_r.y -= negative_y1;
        }

        for (int i = 0; i < linecount; i++) {
            Pmenuabc->write(Tmpbuffer, lines[i].x, lines[i].y, lines[i].text);
        }

        pic8* pframe = Phelmet->get_frame_by_index(25);
        blit8(Tmpbuffer, pframe, helmet_x - HELMET_X_OFFSET, helmet_y - HELMET_Y_OFFSET);
        blit8(Tmpbuffer, Pintro, 0, 0); // TODO - adjust position of Pintro based on screen size
    }

    // Draw the current frame
    // Get the current scroll position
    time -= IntroScrollStartTime;
    int ypos = (int)(time * 2.3);
    if (ypos >= SCREEN_HEIGHT) {
        ScrollingAnimationY = 0;
        return 0;
    }

    // Fill the top half with black
    Tmpbuffer->fill_box(BlackRowPaletteId);
    blit8(Tmpbuffer, BufferMain, 0, SCREEN_HEIGHT - ypos);
    ScrollingAnimationY = SCREEN_HEIGHT - ypos;
    double negative_y1 = (double)ypos - (double)(SCREEN_HEIGHT);

    for (int i = 0; i < BallCount; i++) {
        if (!State->animatedmenus) {
            break;
        }
        Balls[i].current_r.y += negative_y1;
        // Draw big circle
        render_balls(Balls[i].current_r, Balls[i].radius, BufferBall);
        // Draw two inner circles
        double rotation = Balls[i].current_rotation;
        vect2 small_offset(cos(rotation) * Balls[i].radius * 0.5, sin(rotation) * Balls[i].radius * 0.5);
        render_balls(Balls[i].current_r + small_offset, Balls[i].radius * 0.25, BufferMain);
        render_balls(Balls[i].current_r - small_offset, Balls[i].radius * 0.25, BufferMain);
        Balls[i].current_r.y -= negative_y1;
    }

    for (int i = 0; i < linecount; i++) {
        Pmenuabc->write(Tmpbuffer, lines[i].x, lines[i].y + ypos - SCREEN_HEIGHT, lines[i].text);
    }

    pic8* pframe;
    if (State->animatedmenus) {
        pframe = Phelmet->get_frame_by_time(time * 0.0024);
    } else {
        pframe = Phelmet->get_frame_by_index(25);
    }
    // TODO probably a bug that there's an extra +1 here for helmet_y:
    blit8(Tmpbuffer, pframe, helmet_x - HELMET_X_OFFSET, helmet_y - HELMET_Y_OFFSET + (ypos - SCREEN_HEIGHT) + 1);

    blit8(Tmpbuffer, Pintro, SCREEN_WIDTH / 2 - 320, ypos); // TODO adjust y pos based on vertical resolution of screen
    blit_front(Tmpbuffer);

    return 1;
}

// Render an error to the screen
void render_error(const char* text1, const char* text2, const char* text3) {
    // Tile the background vertically
    int y = 0;
    int odd_row = false;
    while (y < SCREEN_HEIGHT) {
        // Every second row is offset
        int x = 0;
        if (odd_row) {
            x = -(BackgroundTileMain->getxsize() / 2);
        }
        odd_row = !odd_row;

        // Tile horizontally
        while (x < SCREEN_WIDTH) {
            blit8(BufferMain, BackgroundTileMain, x, y);
            x += BackgroundTileMain->getxsize();
        }
        y += BackgroundTileMain->getysize();
    }

    // Process the text by making sure each line is at most ERROR_ROW_MAX_LENGTH characters long
    // We break up each text1/text2/text3 into multiple components, each of max length ERROR_ROW_MAX_LENGTH
    // We break it up on the last ' ' character, or if none exists, then we just break the word
    // We can have a total of ERROR_MAX_ROWS segments
    int line_count = 0;
    for (int text_count = 0; text_count < 3; text_count++) {
        const char* ptext = text1;
        if (text_count == 1) {
            ptext = text2;
        } else if (text_count == 2) {
            ptext = text3;
        }

        if (!ptext) {
            break;
        }

        char* pbuffer = HibaTextBuffer[line_count];

        while (true) {
            if (line_count >= ERROR_MAX_ROWS) {
                break;
            }

            // The text is too long, break it up
            if (strlen(ptext) > ERROR_ROW_MAX_LENGTH) {
                int i;
                // Find the last ' ' character
                for (i = ERROR_ROW_MAX_LENGTH; i > 0; i--) {
                    if (ptext[i] == ' ') {
                        break;
                    }
                }
                if (i <= 0) {
                    // No ' ' found, just cut at the end and copy to the buffer
                    strncpy(pbuffer, ptext, ERROR_ROW_MAX_LENGTH);
                    line_count++;
                    pbuffer = HibaTextBuffer[line_count];
                    ptext += ERROR_ROW_MAX_LENGTH;
                } else {
                    // Cut at the ' ' and copy to the buffer
                    strncpy(pbuffer, ptext, i);
                    line_count++;
                    pbuffer = HibaTextBuffer[line_count];
                    ptext += i;
                    while (ptext[i] == ' ') {
                        ptext += 1;
                    }
                }
            } else {
                // Text is not too long, we need to copy this last bit and then we are done
                strcpy(HibaTextBuffer[line_count], ptext);
                line_count++;
                break;
            }
        }
    }
    // Write all the text to the screen
    for (int i = 0; i < line_count; i++) {
        int y = i * 40 + line_count * -20 + 220 * (SCREEN_HEIGHT / 480);
        Pmenuabc->write_centered(BufferMain, SCREEN_WIDTH / 2, y, HibaTextBuffer[i], -1000);
    }
    // Display the error message
    blit_front(BufferMain);
    if (Pmenupal) {
        Pmenupal->set();
    }
}