#include "digit.h"
#include "besttime.h"
#include "lgrfile.h"
#include "pic8.h"
#include "w_v.h"
#include "all.h"

// Timer

enum seven_segment_digit_display {
    VERTICAL_BOTTOMLEFT,
    VERTICAL_BOTTOMRIGHT,
    VERTICAL_TOPLEFT,
    VERTICAL_TOPRIGHT,
    HORIZONTAL_BOTTOM,
    HORIZONTAL_MIDDLE,
    HORIZONTAL_TOP,
};

static pic8* ReferencePpic;
static unsigned char* ReferencePaletteMap;

static int DigitLineWidth, DigitLineHeight;
static int DigitSpacing, DigitAndColonSpacing;
static int ColonOffsetX, ColonOffsetY1, ColonOffsetY2;

// Draw ":"
static void draw_colon(int x, int y) {
    ReferencePpic->timer_horizontal_line(x + ColonOffsetX, y + ColonOffsetY1, 2, ReferencePaletteMap);
    ReferencePpic->timer_horizontal_line(x + ColonOffsetX, y + ColonOffsetY1 + 1, 2, ReferencePaletteMap);
    ReferencePpic->timer_horizontal_line(x + ColonOffsetX, y + ColonOffsetY2, 2, ReferencePaletteMap);
    ReferencePpic->timer_horizontal_line(x + ColonOffsetX, y + ColonOffsetY2 + 1, 2, ReferencePaletteMap);
}

// Draw one line in the seven segment digit display
static void draw_digit_segment(seven_segment_digit_display segment, int x, int y) {
    switch (segment) {
    case VERTICAL_BOTTOMLEFT:
        ReferencePpic->timer_vertical_line(x, y + 1, DigitLineHeight, ReferencePaletteMap);
        break;
    case VERTICAL_BOTTOMRIGHT:
        ReferencePpic->timer_vertical_line(x + DigitLineWidth + 1, y + 1, DigitLineHeight, ReferencePaletteMap);
        break;
    case VERTICAL_TOPLEFT:
        ReferencePpic->timer_vertical_line(x, y + DigitLineHeight + 2, DigitLineHeight, ReferencePaletteMap);
        break;
    case VERTICAL_TOPRIGHT:
        ReferencePpic->timer_vertical_line(x + DigitLineWidth + 1, y + DigitLineHeight + 2, DigitLineHeight,
                                           ReferencePaletteMap);
        break;
    case HORIZONTAL_BOTTOM:
        ReferencePpic->timer_horizontal_line(x + 1, y, DigitLineWidth, ReferencePaletteMap);
        break;
    case HORIZONTAL_MIDDLE:
        ReferencePpic->timer_horizontal_line(x + 1, y + DigitLineHeight + 1, DigitLineWidth, ReferencePaletteMap);
        break;
    case HORIZONTAL_TOP:
        ReferencePpic->timer_horizontal_line(x + 1, y + DigitLineHeight + DigitLineHeight + 2, DigitLineWidth,
                                             ReferencePaletteMap);
        break;
    default:
        internal_error("draw_digit_segment out of range!");
        break;
    }
}

// Draw one digit
static void draw_digit(int c, int x, int y) {
    switch (c) {
    case '0':
        draw_digit_segment(HORIZONTAL_BOTTOM, x, y);
        draw_digit_segment(VERTICAL_BOTTOMLEFT, x, y);
        draw_digit_segment(VERTICAL_BOTTOMRIGHT, x, y);
        draw_digit_segment(VERTICAL_TOPLEFT, x, y);
        draw_digit_segment(VERTICAL_TOPRIGHT, x, y);
        draw_digit_segment(HORIZONTAL_TOP, x, y);
        break;
    case '1':
        draw_digit_segment(VERTICAL_BOTTOMRIGHT, x, y);
        draw_digit_segment(VERTICAL_TOPRIGHT, x, y);
        break;
    case '2':
        draw_digit_segment(HORIZONTAL_BOTTOM, x, y);
        draw_digit_segment(VERTICAL_BOTTOMLEFT, x, y);
        draw_digit_segment(HORIZONTAL_MIDDLE, x, y);
        draw_digit_segment(VERTICAL_TOPRIGHT, x, y);
        draw_digit_segment(HORIZONTAL_TOP, x, y);
        break;
    case '3':
        draw_digit_segment(HORIZONTAL_BOTTOM, x, y);
        draw_digit_segment(VERTICAL_BOTTOMRIGHT, x, y);
        draw_digit_segment(HORIZONTAL_MIDDLE, x, y);
        draw_digit_segment(VERTICAL_TOPRIGHT, x, y);
        draw_digit_segment(HORIZONTAL_TOP, x, y);
        break;
    case '4':
        draw_digit_segment(VERTICAL_BOTTOMRIGHT, x, y);
        draw_digit_segment(HORIZONTAL_MIDDLE, x, y);
        draw_digit_segment(VERTICAL_TOPLEFT, x, y);
        draw_digit_segment(VERTICAL_TOPRIGHT, x, y);
        break;
    case '5':
        draw_digit_segment(HORIZONTAL_BOTTOM, x, y);
        draw_digit_segment(VERTICAL_BOTTOMRIGHT, x, y);
        draw_digit_segment(HORIZONTAL_MIDDLE, x, y);
        draw_digit_segment(VERTICAL_TOPLEFT, x, y);
        draw_digit_segment(HORIZONTAL_TOP, x, y);
        break;
    case '6':
        draw_digit_segment(HORIZONTAL_BOTTOM, x, y);
        draw_digit_segment(VERTICAL_BOTTOMLEFT, x, y);
        draw_digit_segment(VERTICAL_BOTTOMRIGHT, x, y);
        draw_digit_segment(HORIZONTAL_MIDDLE, x, y);
        draw_digit_segment(VERTICAL_TOPLEFT, x, y);
        draw_digit_segment(HORIZONTAL_TOP, x, y);
        break;
    case '7':
        draw_digit_segment(VERTICAL_BOTTOMRIGHT, x, y);
        draw_digit_segment(VERTICAL_TOPRIGHT, x, y);
        draw_digit_segment(HORIZONTAL_TOP, x, y);
        break;
    case '8':
        draw_digit_segment(HORIZONTAL_BOTTOM, x, y);
        draw_digit_segment(VERTICAL_BOTTOMLEFT, x, y);
        draw_digit_segment(VERTICAL_BOTTOMRIGHT, x, y);
        draw_digit_segment(HORIZONTAL_MIDDLE, x, y);
        draw_digit_segment(VERTICAL_TOPLEFT, x, y);
        draw_digit_segment(VERTICAL_TOPRIGHT, x, y);
        draw_digit_segment(HORIZONTAL_TOP, x, y);
        break;
    case '9':
        draw_digit_segment(HORIZONTAL_BOTTOM, x, y);
        draw_digit_segment(VERTICAL_BOTTOMRIGHT, x, y);
        draw_digit_segment(HORIZONTAL_MIDDLE, x, y);
        draw_digit_segment(VERTICAL_TOPLEFT, x, y);
        draw_digit_segment(VERTICAL_TOPRIGHT, x, y);
        draw_digit_segment(HORIZONTAL_TOP, x, y);
        break;
    default:
        internal_error("draw_digit c out of range!");
    }
}

// Draw one time (00:00:00)
static void draw_timer(const char* time_text, int x, int y) {
    draw_digit(time_text[0], x, y);
    x += DigitSpacing;
    draw_digit(time_text[1], x, y);
    draw_colon(x, y);
    x += DigitAndColonSpacing;
    draw_digit(time_text[3], x, y);
    x += DigitSpacing;
    draw_digit(time_text[4], x, y);
    draw_colon(x, y);
    x += DigitAndColonSpacing;
    draw_digit(time_text[6], x, y);
    x += DigitSpacing;
    draw_digit(time_text[7], x, y);
}

// Draw the 3 times: Best Time, Flag Tag Time, Current Time
void draw_timers(const char* best_time_text, double flag_tag_time, double current_time, pic8* ppic8, int ppic_xsize,
                 int ppic_ysize) {
    ReferencePpic = ppic8;
    ReferencePaletteMap = Plgr->timer_palette_map;

    static const double BaseLineHeight = 16.0;
    static const double BaseLineWidth = 10.0;
    static const double BaseSpacing = 4.0;
    static const double BaseColonWidth = 4.0;

    // Positioning calculations
    double width_ratio = ppic_xsize * (1.0 / SCREEN_WIDTH);
    double height_ratio = ppic_ysize * (1.0 / SCREEN_HEIGHT);
    int best_time_x = (int)(width_ratio * 28.0);
    int y = (int)(height_ratio * 420.0);

    // Digit positioning
    DigitLineWidth = (int)(height_ratio * BaseLineWidth);
    DigitLineHeight = (int)(height_ratio * BaseLineHeight);
    DigitSpacing = (int)(height_ratio * (1.0 + BaseLineWidth + 1.0 + BaseSpacing));

    // Colon positioning:
    DigitAndColonSpacing =
        (int)(height_ratio * (1.0 + BaseLineWidth + 1.0 + BaseSpacing + BaseColonWidth + BaseSpacing));
    ColonOffsetX = (int)(height_ratio * (1.0 + BaseLineWidth + 1.0 + BaseSpacing + 1.0));
    ColonOffsetY1 = (int)(height_ratio * 9.0);
    ColonOffsetY2 = (int)(height_ratio * 23.0);

    // Calculate current time
    static const double time_conversion_ratio = 100.0 / (182.0 * 0.0024);
    int current_time_centiseconds = (int)(time_conversion_ratio * current_time);
    char current_time_text[20];
    centiseconds_to_string(current_time_centiseconds, current_time_text, false);

    // Draw best time
    if (best_time_text[0] != 0) {
        draw_timer(best_time_text, best_time_x, y);
    }

    // Draw current time
    int timer_width = (3 * DigitSpacing + 2 * DigitAndColonSpacing + (int)(height_ratio * (1.0 + BaseLineWidth + 1.0)));
    int current_time_x = ppic_xsize - timer_width - best_time_x;
    draw_timer(current_time_text, current_time_x, y);

    // Calculate and draw flag tag time
    if (flag_tag_time >= 0.0) {
        int flag_tag_time_centiseconds = (int)(time_conversion_ratio * flag_tag_time);
        char flag_tag_time_text[20];
        centiseconds_to_string(flag_tag_time_centiseconds, flag_tag_time_text, false);
        draw_timer(flag_tag_time_text, (current_time_x + best_time_x) >> 1, y);
    }
}
