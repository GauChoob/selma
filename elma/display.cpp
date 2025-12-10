#include "display.h"
#include "d_pic.h"
#include "edituj.h"
#include "menukep.h"
#include "pic8.h"
#include "topol.h"
#include "w_v.h"
#include "all.h"

// Internal Editor Zoom and Line Drawing

bool RedrawingEntireTopol = false;

// Top-left corner of main internal editor screen in pixels
int EditorMenuX = 107;
int EditorMenuY = 36;

// Internal editor screen dimensions
static int Fxsize = SCREEN_WIDTH;
static int Fysize = SCREEN_HEIGHT;

// Zoom-out limit x (elmameters)
static double ZoomMaxXsize = 170.0;
// Ratio of main internal editor screen width/height
static double AspectRatio = double((Fxsize - EditorMenuX - 1)) / (Fysize - EditorMenuY - 1);
// Zoom-out limit y (elmameters)
static double ZoomMaxYsize = ZoomMaxXsize / AspectRatio;

// Top-left corner of main internal editor screen in elmameters
static vect2 EditorTopLeft(-10.0, -10.0);
// Bottom-right corner of main internal editor screen in elmameters
static vect2 EditorBottomRight(-10.0 + 20.0 * AspectRatio, 10.0);

// Render scale factor
static double EditorMetersToPixels = 1.0;
static double EditorPixelsToMeters = 1.0;

// Convert pixel x to elmameter x
double pixel_to_meter_x(int x) { return (x - EditorMenuX) * EditorPixelsToMeters + EditorTopLeft.x; }

// Convert pixel y to elmameter y
double pixel_to_meter_y(int y) { return (y - EditorMenuY) * EditorPixelsToMeters + EditorTopLeft.y; }

// Convert elmameter x to pixel x
int meter_to_pixel_x(double x) {
    double outx = (x - EditorTopLeft.x) * EditorMetersToPixels;
    return (int)(outx + 0.5 + EditorMenuX);
}

// Convert elmameter y to pixel y
int meter_to_pixel_y(double y) {
    double outy = (y - EditorTopLeft.y) * EditorMetersToPixels;
    return (int)(outy + 0.5 + EditorMenuY);
}

// Convert pixel (x,y) to elmameter vect2
vect2 pixel_to_meter(int x, int y) { return vect2(pixel_to_meter_x(x), pixel_to_meter_y(y)); }

// Center of internal editor screen in elmameters
static vect2 EditorCenter;
// Distance from center of internal editor screen to corner
static double EditorDiagonalLength = 1.0;

// Zoom-in limit
static double ZoomMinXsize = 0.017;

// Zoom to specified size
void zoom(vect2 center, double xsize_meters) {
    // Bound min/max zoom
    if (xsize_meters < ZoomMinXsize) {
        xsize_meters = ZoomMinXsize;
    }
    if (xsize_meters > ZoomMaxXsize) {
        xsize_meters = ZoomMaxXsize;
    }
    // Calculate top-left and bottom-right screen corners
    EditorTopLeft.x = center.x - xsize_meters * 0.5;
    EditorBottomRight.x = center.x + xsize_meters * 0.5;
    double ysize = xsize_meters / AspectRatio;
    EditorTopLeft.y = center.y - ysize * 0.5;
    EditorBottomRight.y = center.y + ysize * 0.5;
    // Calculate conversion ratio between pixels and elmameters
    EditorMetersToPixels = (Fxsize - EditorMenuX - 1) / (EditorBottomRight.x - EditorTopLeft.x);
    EditorPixelsToMeters = 1.0 / EditorMetersToPixels;

    // Disallow zooming too far away from the level. Nudge the view back towards the center if needed
    double x1, y1, x2, y2;
    Ptop->get_min_max(&x1, &y1, &x2, &y2, true);
    double dx = 0.0;
    double dy = 0.0;
    if (EditorTopLeft.x < x2 - ZoomMaxXsize) {
        dx = (x2 - ZoomMaxXsize) - EditorTopLeft.x;
    }
    if (EditorBottomRight.x > x1 + ZoomMaxXsize) {
        dx = -(EditorBottomRight.x - (x1 + ZoomMaxXsize));
    }
    if (EditorTopLeft.y < y2 - ZoomMaxYsize) {
        dy = (y2 - ZoomMaxYsize) - EditorTopLeft.y;
    }
    if (EditorBottomRight.y > y1 + ZoomMaxYsize) {
        dy = -(EditorBottomRight.y - (y1 + ZoomMaxYsize));
    }
    EditorTopLeft.x += dx;
    EditorTopLeft.y += dy;
    EditorBottomRight.x += dx;
    EditorBottomRight.y += dy;

    // Recalculate center of display and diagonal length from center to corner of display
    EditorCenter = (EditorTopLeft + EditorBottomRight) * 0.5;
    EditorDiagonalLength = (EditorBottomRight.x - EditorTopLeft.x) * sqrt(2.0) / 2.0 * 1.01;
}

void zoom_out() { zoom((EditorTopLeft + EditorBottomRight) * 0.5, fabs(EditorBottomRight.x - EditorTopLeft.x) * 1.5); }

// Zoom-In in elmameters
static void zoom_in_meters(double x1, double y1, double x2, double y2) {
    // Normalize so x1, y1 are smaller than x2, y2
    if (x2 < x1) {
        double tmp = x1;
        x1 = x2;
        x2 = tmp;
    }
    if (y2 < y1) {
        double tmp = y1;
        y1 = y2;
        y2 = tmp;
    }
    // Don't zoom if zero width or height
    if (x2 - x1 < 0.0000001 || y2 - y1 < 0.0000001) {
        return;
    }
    // Calculate center of zoom in
    vect2 kozep((x2 + x1) * 0.5, (y2 + y1) * 0.5);
    // Use either the width or height to zoom. Use the dimension that results in the biggest zoom-in
    if ((x2 - x1) / (y2 - y1) > AspectRatio) {
        zoom(kozep, x2 - x1);
    } else {
        zoom(kozep, (y2 - y1) * AspectRatio);
    }
}

// Zoom-In in pixels
void zoom_in(int x1, int y1, int x2, int y2) {
    zoom_in_meters(pixel_to_meter_x(x1), pixel_to_meter_y(y1), pixel_to_meter_x(x2), pixel_to_meter_y(y2));
}

// Zoom Full
void zoom_fill() {
    double x1, y1, x2, y2;
    Ptop->get_min_max(&x1, &y1, &x2, &y2, true);
    double x0 = (x1 + x2) * 0.5;
    double xedge = (x2 - x1) * 0.5 * 1.05;
    double y0 = (y1 + y2) * 0.5;
    double yedge = (y2 - y1) * 0.5 * 1.05;
    x1 = x0 - xedge;
    x2 = x0 + xedge;
    y1 = y0 - yedge;
    y2 = y0 + yedge;
    zoom_in_meters(x1, y1, x2, y2);
}

// Draw a line onto the screen from p1 to p2
// If dotted, draw a dotted line
void render_line(vect2 p1, vect2 p2, bool dotted) {
    // Skip if line is too short
    if (abs(p2 - p1) < 0.00000001) {
        return;
    }
    // Check to see if the endpoints are outside of the screen render zone
    bool p1_off_screen = false;
    if (abs(p1 - EditorCenter) > EditorDiagonalLength * 0.999) {
        p1_off_screen = true;
    }
    bool p2_off_screen = false;
    if (abs(p2 - EditorCenter) > EditorDiagonalLength * 0.999) {
        p2_off_screen = true;
    }
    // If both points are outside the screen render zone, calculate the closest distance between the center of the
    // screen and the line. If this line isn't within the radius of the screen render zone, we don't need to render the
    // line at all
    if (p1_off_screen && p2_off_screen) {
        if (point_segment_distance(EditorCenter, p1, p2 - p1) / EditorDiagonalLength > 0.998) {
            return;
        }
    }
    // For each point that is out of screen, shorten the line to only be near the screen render zone
    // Shorten the line assuming the screen is a circle, and getting the intersection between this circle and the line
    if (p1_off_screen) {
        vect2 new_p1;
        if (!line_circle_intersection(p1, p2 - p1, EditorCenter, EditorDiagonalLength, &new_p1)) {
            internal_error("render_line no intersection p1!");
        }
        p1 = new_p1;
    }
    if (p2_off_screen) {
        vect2 new_p2;
        if (!line_circle_intersection(p2, p1 - p2, EditorCenter, EditorDiagonalLength, &new_p2)) {
            internal_error("render_line no intersection p2!");
        }
        p2 = new_p2;
    }

    // Convert line coordinates from pixels to elmameters
    double x1 = (p1.x - EditorTopLeft.x) * EditorMetersToPixels + EditorMenuX;
    double y1 = (p1.y - EditorTopLeft.y) * EditorMetersToPixels + EditorMenuY;
    double x2 = (p2.x - EditorTopLeft.x) * EditorMetersToPixels + EditorMenuX;
    double y2 = (p2.y - EditorTopLeft.y) * EditorMetersToPixels + EditorMenuY;
    // Draw along the longest axis
    if (fabs(x2 - x1) > fabs(y2 - y1)) {
        // Draw along x
        if (x2 == x1) {
            internal_error("render_line x2 == x1!");
        }

        // Invert the points so x1 < x2 if needed
        bool inverted = false;
        if (x2 < x1) {
            inverted = true;
            double tmp = x1;
            x1 = x2;
            x2 = tmp;
            tmp = y1;
            y1 = y2;
            y2 = tmp;
        }

        // Calculate slope and x-intercept
        double m = (y2 - y1) / (x2 - x1);
        double y0 = y1 - m * x1;

        // Draw from x1 - 0.5 to x2 + 0.5
        // or x1 + 1.5 to x2 + 0.5 if we inverted the lines (not sure why, might be a source of pixel-imprecision)
        int xstart = (int)(x1 + 0.5);
        int xend = (int)(x2 + 0.5);
        if (inverted) {
            xstart++;
        } else {
            xend--;
        }
        // Draw the line
        for (int x = xstart; x <= xend; x++) {
            // Dotted line
            if (dotted && x % 4) {
                continue;
            }
            // Calculate the y position and draw it if it is within the internal editor render box
            double yd = y0 + m * x;
            int y = (int)(yd + 0.5);
            if (x >= EditorMenuX && y >= EditorMenuY && x < Fxsize && y < Fysize) {
                // Invert the palette ID
                unsigned char index = BufferMain->gpixel(x, y);
                index += 128;
                BufferMain->ppixel(x, y, index);
                if (!RedrawingEntireTopol) {
                    // Draw directly on screen if necessary
                    ppixel_front(x, y, index);
                }
            }
        }
    } else {
        // Draw along y
        if (y2 == y1) {
            internal_error("render_line y2 == y1!");
        }

        // Invert the points so y1 < y2 if needed
        bool inverted = false;
        if (y2 < y1) {
            inverted = true;
            double tmp = x1;
            x1 = x2;
            x2 = tmp;
            tmp = y1;
            y1 = y2;
            y2 = tmp;
        }

        // Calculate slope and x-intercept
        double m = (x2 - x1) / (y2 - y1);
        double x0 = x1 - m * y1;

        // Draw from y1 - 0.5 to y2 + 0.5
        // or y1 + 1.5 to y2 + 0.5 if we inverted the lines (not sure why, might be a source of pixel-imprecision)
        int xstart = (int)(y1 + 0.5);
        int xend = (int)(y2 + 0.5);
        if (inverted) {
            xstart++;
        } else {
            xend--;
        }

        // Draw the line
        for (int y = (int)(y1 + 0.5); y <= xend; y++) {
            // Dotted line
            if (dotted && y % 4) {
                continue;
            }
            // Calculate the x position and draw it if it is within the internal editor render box
            double xd = x0 + m * y;
            int x = (int)(xd + 0.5);
            if (x >= EditorMenuX && y >= EditorMenuY && x < Fxsize && y < Fysize) {
                // Invert the palette ID
                unsigned char index = BufferMain->gpixel(x, y);
                index += 128;
                BufferMain->ppixel(x, y, index);
                if (!RedrawingEntireTopol) {
                    // Draw directly on screen if necessary
                    ppixel_front(x, y, index);
                }
            }
        }
    }
}

// Get a number representing our zoom, where 1.000 represents the most you can zoom out in 1.11
double get_zoom_value() {
    if (fabs(EditorBottomRight.x - EditorTopLeft.x) == 0.0) {
        internal_error("get_zoom_value 0!");
    }
    return ZoomMaxXsize / fabs(EditorBottomRight.x - EditorTopLeft.x);
}

// Convert a length of 10 pixels to elmameters
double get_10_pixels_in_meters() { return fabs(pixel_to_meter_x(110) - pixel_to_meter_x(100)); }
