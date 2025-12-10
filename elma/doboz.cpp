#include "doboz.h"
#include "kiraj320.h"
#include "kiskep.h"
#include "pic8.h"
#include "all.h"

// Kiskep Renderer

/**
 * A Q16.16 fixed-point number. The upper 16 bits represents the integer amount,
 * and the lower 16 bits represent the decimal part of the number. So for
 * example, 0x00010000 is 1.0, 0x00018000 is 1.5, 0x00020000 is 2.0, etc
 * Some helpful links:
 * https://en.wikipedia.org/wiki/Fixed-point_arithmetic
 * https://en.wikipedia.org/wiki/Q_(number_format)
 */
typedef int SignedFixedPoint;
constexpr int SignedFixedPoint_FractionBits = 16;

static inline SignedFixedPoint double_to_fixedpoint32(const double val) {
    return static_cast<SignedFixedPoint>(val * (double)(1 << SignedFixedPoint_FractionBits));
}

static inline int fixedpoint32_to_int(const SignedFixedPoint val) {
    return static_cast<int>(val >> SignedFixedPoint_FractionBits);
}

bool StretchEnabled = false;
static double StretchFactor = 1.0;
static vect2 StretchCenter = Vect2i;
static vect2 StretchAxis = Vect2i;
static double StretchMetersToPixels = 1.0;

// Tolerance for a perfectly unrotated bike (0/90/180/270 degrees), in radians
static const double MinimumAffinePicRotation = 0.005;

// Render a horizontal slice of pixels into the target pdest by grabbing a diagonal slice of pixel data from affine_pic
// transparency is the transparent palette id
// length is the length of pixels to draw into pdest
// pixels is the graphical data from a affine_pic
// x/y is the starting position within pixels
// dx/dy is the delta to the next pixel to grab from affine_pic with every pixel we draw
static void draw_affine_pic_row(unsigned char transparency, short length, unsigned char* pdest, unsigned char* pixels,
                                SignedFixedPoint affine_pic_x, SignedFixedPoint affine_pic_y, SignedFixedPoint dx,
                                SignedFixedPoint dy) {
    // The lower 16 bits are the fraction and the upper 16 bits are the integer amount
    // Let's create references to the integer part of x and y
    short* x_integer = (short*)(&affine_pic_x);
    x_integer++;
    short* y_integer = (short*)(&affine_pic_y);
    y_integer++;
    // Draw the horizontal row of pixels
    for (short x = 0; x < length; x++) {
        // Grab the pixel from pixels and draw it
        unsigned short pic_x = *x_integer;
        unsigned short pic_y = *y_integer;
        pic_y = (pic_y << 8) + pic_x;

        unsigned char c = pixels[pic_y];
        if (c != transparency) {
            pdest[x] = c;
        }

        // Update x/y to grab the next pixel from pixels
        affine_pic_x += dx;
        affine_pic_y += dy;
    }
}

// Set the properties of the bike being squished during turning
// bike_centerpoint = flipping centerpoint
// bike_i = bike right direction (direction of scaling)
// stretch = stretch amount (-1.0 to 1.0)
// meters_to_pixels = zoom
void set_stretch_transformation_parameters(vect2 bike_centerpoint, vect2 bike_i, double stretch,
                                           double meters_to_pixels) {
    StretchCenter = bike_centerpoint;
    bike_i.normalize();
    StretchAxis = bike_i;
    StretchFactor = stretch;
    StretchMetersToPixels = meters_to_pixels;
}

/* Apply an affine transformation to a affine_pic (bike graphic) to draw it onto ppic

   u = horizontal axis vector
   v = vertical axis vector
   r = bottom-left corner of image

   See the image in schematics*/
void draw_affine_pic(pic8* ppic, affine_pic* paffine, vect2 u, vect2 v, vect2 r) {
    // Transparency
    unsigned char transparency = paffine->transparency;

    // Bike is turning! Let's stretch the bike
    if (StretchEnabled) {
        // Convert the coordinates from pixels to elmameters, since the StretchEnabled vars are in elmameters
        r.x /= StretchMetersToPixels;
        r.y /= StretchMetersToPixels;
        u.x /= StretchMetersToPixels;
        u.y /= StretchMetersToPixels;
        v.x /= StretchMetersToPixels;
        v.y /= StretchMetersToPixels;

        // Stretch coordinate r
        double distance = (r - StretchCenter) * StretchAxis;
        vect2 delta = (distance * (1.0 - StretchFactor)) * StretchAxis;
        r = r - delta;

        // Stretch coordinate u
        distance = u * StretchAxis;
        delta = (distance * (1.0 - StretchFactor)) * StretchAxis;
        u = u - delta;

        // Stretch coordinate v
        distance = v * StretchAxis;
        delta = (distance * (1.0 - StretchFactor)) * StretchAxis;
        v = v - delta;

        // Convert the coordinates back into pixels
        r.x *= StretchMetersToPixels;
        r.y *= StretchMetersToPixels;
        u.x *= StretchMetersToPixels;
        u.y *= StretchMetersToPixels;
        v.x *= StretchMetersToPixels;
        v.y *= StretchMetersToPixels;
    }

    // Check if the picture is rotated at a 90-degree offset +- tolerance of MinimumAffinePicRotation.
    // The reason why we do this is linear algebra: it is impossible to invert a matrix that represents a rotation
    // of exactly 0/90/180/270 degrees
    // We don't need to do angle = tan-1(y/x) because for small values of x, tan(x) is approximately equal to x
    bool needs_rotation = false;
    bool positive_rotation_direction = false;
    if (u.x == 0.0) {
        // Perfectly upright
        needs_rotation = true;
    } else {
        if (fabs(u.y / u.x) < MinimumAffinePicRotation) {
            // Upright within tolerance of approximately MinimumAffinePicRotation radians
            needs_rotation = true;
            if (u.y / u.x > 0) {
                // Is slightly rotated clockwise (as opposed to counter-clockwise)
                positive_rotation_direction = true;
            }
        }
    }
    if (v.x == 0.0) {
        // Perfectly sideways
        needs_rotation = true;
    } else {
        if (fabs(v.y / v.x) < MinimumAffinePicRotation) {
            // Sideways within tolerance of approximately MinimumAffinePicRotation radians
            needs_rotation = true;
            if (v.y / v.x > 0) {
                // Is slightly rotated clockwise (as opposed to counter-clockwise)
                positive_rotation_direction = true;
            }
        }
    }

    // Rotate the picture away from the 90-degree offset
    if (needs_rotation) {
        if (positive_rotation_direction) {
            u.rotate(MinimumAffinePicRotation);
            v.rotate(MinimumAffinePicRotation);
        } else {
            u.rotate(-MinimumAffinePicRotation);
            v.rotate(-MinimumAffinePicRotation);
        }
    }

    // For turning bike, we give up on a real proper check, and if the bike is still not properly rotated away from
    // 90-degrees, we just keep rotating it in tiny increments...
    if (StretchEnabled) {
        needs_rotation = true;
        while (needs_rotation) {
            needs_rotation = false;
            if (u.x == 0) {
                needs_rotation = true;
            }
            if (fabs(u.y / u.x) < MinimumAffinePicRotation) {
                needs_rotation = true;
            }
            if (u.y == 0) {
                needs_rotation = true;
            }
            if (fabs(u.x / u.y) < MinimumAffinePicRotation) {
                needs_rotation = true;
            }
            if (v.x == 0) {
                needs_rotation = true;
            }
            if (fabs(v.y / v.x) < MinimumAffinePicRotation) {
                needs_rotation = true;
            }
            if (v.y == 0) {
                needs_rotation = true;
            }
            if (fabs(v.x / v.y) < MinimumAffinePicRotation) {
                needs_rotation = true;
            }
            if (needs_rotation) {
                u.rotate(MinimumAffinePicRotation);
                v.rotate(MinimumAffinePicRotation);
            }
        }
    }

    // Calculate inverse transformation matrix
    vect2 u_pixel = u * (1.0 / (paffine->xsize - 1)); // Distance between each rendered pixel horizontally
    vect2 v_pixel = v * (1.0 / (paffine->ysize - 1)); // Distance between each rendered pixel vertically
    /*
    Matrix:
    u_pixel.x v_pixel.x           a b
    u_pixel.y v_pixel.y    i.e.   c d
    Inverse of matrix = (1/determinant)* d  -b
                                        -c  a
    Determinant of matrix = (ad - bc)
    */
    double det_reciprocal = 1.0 / (u_pixel.x * v_pixel.y - v_pixel.x * u_pixel.y);
    vect2 inverse_i(v_pixel.y * det_reciprocal, -u_pixel.y * det_reciprocal);
    vect2 inverse_j(-v_pixel.x * det_reciprocal, u_pixel.x * det_reciprocal);
    /* Inverse matrix:
    inverse_i.x inverse_j.x
    inverse_i.y inverse_j.y
    */

    // Check to see if any part of the image is out of bounds

    // X out of bounds? (get xmin and xmax by grabbing the lowest and highest point of the 4 coordinates of the
    // render square)
    double max_value = 0.0;
    double min_value = 0.0;
    if (u.x > 0) {
        if (v.x > 0) {
            // u pos, v pos:
            max_value = r.x + u.x + v.x;
            min_value = r.x;
        } else {
            // u pos, v neg:
            max_value = r.x + u.x;
            min_value = r.x + v.x;
        }
    } else {
        if (v.x > 0) {
            // u neg, v pos:
            max_value = r.x + v.x;
            min_value = r.x + u.x;
        } else {
            // u neg, v neg:
            max_value = r.x;
            min_value = r.x + u.x + v.x;
        }
    }
    bool possibly_out_of_bounds = false;
    if (max_value > AffineScreenRight) {
        // Out of bounds +x
        possibly_out_of_bounds = true;
    }
    if (min_value < AffineScreenLeft) {
        // Out of bounds -x
        possibly_out_of_bounds = true;
    }

    // Y out of bounds?
    // At the same time, let's grab the coordinate of the very top of the image (apex)
    vect2 apex;
    if (u.y > 0) {
        if (v.y > 0) {
            // u pos, v pos:
            apex = r + u + v;
            min_value = r.y;
        } else {
            // u pos, v neg:
            apex = r + u;
            min_value = r.y + v.y;
        }
    } else {
        if (v.y > 0) {
            // u neg, v pos:
            apex = r + v;
            min_value = r.y + u.y;
        } else {
            // u neg, v neg:
            apex = r;
            min_value = r.y + u.y + v.y;
        }
    }
    max_value = apex.y;
    if (max_value > AffineScreenBottom) {
        // Out of bounds +y
        possibly_out_of_bounds = true;
    }
    if (min_value < AffineScreenTop) {
        // Out of bounds -y
        possibly_out_of_bounds = true;
    }

    // From the previous section, we have the highest point of the 4 points (csus). This will be our starting point
    int x_left = (int)(apex.x);
    int y = (int)(apex.y);
    double apex_y = y;

    // For each y, we need to calculate the x range where we need to render the bike
    // We do this by calculating two different ranges for the row y (top-most row)
    // 1) We extend the lines r->r+u and r+v->r+u+v to height y. This way we get an xleft and xright
    // (plane1_left/plane1_right) 2) We extend the lines r->r+v and r+u->r+u+v to height y. This way we get an
    // xleft and xright (plane2_left/plane2_right) When the x position is within BOTH plane1_left<->plane1_right and
    // plane2_left<->plane2_right, then we know the pixel should be rendered Later on, every time we move to a new row,
    // we calculate a new value for hat bal/jobb 1/2
    SignedFixedPoint plane1_left, plane1_right;
    double plane1_slope = u.x / u.y; // u slope
    SignedFixedPoint plane2_left, plane2_right;
    double plane2_slope = v.x / v.y; // v slope
    // StretchEnabled, maybe see the default case first for simplicity? The only difference is the calculation is
    // different to decide which x should be left and which should be right, otherwise it is the same. We could have
    // skipped all of these branches if we just computed all the values and swapped the values if bal is larger than
    // jobb (probably less processing power too)
    if (StretchEnabled) {
        // This calculation is more complicated because u and v are not guaranteed to be orthogonal
        // comparison_x calculates the x value of the line (r+v->r+u+v) when it reaches the same height as r.y. This way
        // we've manually calculated whether r + u + v is to the right of r
        double comparison_x = r.x + v.x - (u.x / u.y) * v.y;
        if (r.x < comparison_x) {
            plane1_left = double_to_fixedpoint32(r.x + (apex_y - r.y) * plane1_slope);
            plane1_right = double_to_fixedpoint32(r.x + v.x + (apex_y - r.y - v.y) * plane1_slope);
        } else {
            plane1_right = double_to_fixedpoint32(r.x + (apex_y - r.y) * plane1_slope);
            plane1_left = double_to_fixedpoint32(r.x + v.x + (apex_y - r.y - v.y) * plane1_slope);
        }
        // Similar calculation here but for the other plane (r+u->r+u+v)
        comparison_x = r.x + u.x - (v.x / v.y) * u.y;
        if (r.x < comparison_x) {
            plane2_left = double_to_fixedpoint32(r.x + (apex_y - r.y) * plane2_slope);
            plane2_right = double_to_fixedpoint32(r.x + u.x + (apex_y - r.y - u.y) * plane2_slope);
        } else {
            plane2_right = double_to_fixedpoint32(r.x + (apex_y - r.y) * plane2_slope);
            plane2_left = double_to_fixedpoint32(r.x + u.x + (apex_y - r.y - u.y) * plane2_slope);
        }
    } else {
        if (v.x > 0) {
            // (r+u) is more to the left than (r+u+v), even if the picture is upside-down
            // bal = left
            // jobb = right
            // Left = Get the x coordinate of the line r->r+u at height apex_y
            plane1_left = double_to_fixedpoint32(r.x + (apex_y - r.y) * plane1_slope);
            // Right = Get the x coordinate of the line r+v->r+u+v at height apex_y (more-or-less
            // corresponds to apex.x, accounting for rounding)
            plane1_right = double_to_fixedpoint32(r.x + v.x + (apex_y - r.y - v.y) * plane1_slope);
        } else {
            // (r+u+v) is more to the left than (r+u)
            // Right = Get the x coordinate of the line r->r+u at height apex_y
            plane1_right = double_to_fixedpoint32(r.x + (apex_y - r.y) * plane1_slope);
            // Left = Get the x coordinate of the line r+v->r+u+v at height apex_y (more-or-less
            // corresponds to apex.x, accounting for rounding)
            plane1_left = double_to_fixedpoint32(r.x + v.x + (apex_y - r.y - v.y) * plane1_slope);
        }
        if (u.x > 0) {
            // (r+v) is more to the left than (r+u+v)
            // Left = Get the x coordinate of the line r->r+v at height
            // apex_y (more-or-less corresponds to apex.x, accounting for rounding)
            plane2_left = double_to_fixedpoint32(r.x + (apex_y - r.y) * plane2_slope);
            // Right = Get the x coordinate of the line r+u->r+u+v at height apex_y
            plane2_right = double_to_fixedpoint32(r.x + u.x + (apex_y - r.y - u.y) * plane2_slope);
        } else {
            // (r+u+v) is more to the left than (r+v)
            // Right = Get the x coordinate of the line r->r+v at height apex_y (more-or-less
            // corresponds to apex.x, accounting for rounding)
            plane2_right = double_to_fixedpoint32(r.x + (apex_y - r.y) * plane2_slope);
            // Left = Get the x coordinate of the line r+u->r+u+v at height apex_y
            plane2_left = double_to_fixedpoint32(r.x + u.x + (apex_y - r.y - u.y) * plane2_slope);
        }
    }
    // All the plane numbers are  multiplied by 65536 to turn them into Q16.16 fixed-point numbers
    SignedFixedPoint plane1_slope_q = double_to_fixedpoint32(plane1_slope);
    SignedFixedPoint plane2_slope_q = double_to_fixedpoint32(plane2_slope);

    // Apply transformation to the top-most point to get affine_pic coordinates: inverted_matrix*diff
    // Add 0.5 to get the center of the pixel instead of the corner of the pixel
    // Turn into fixed-point number
    vect2 diff = vect2(x_left, y) - r;
    vect2 pic_origin = vect2(0.5, 0.5) + diff.x * inverse_i + diff.y * inverse_j;
    SignedFixedPoint affine_pic_x = double_to_fixedpoint32(pic_origin.x);
    SignedFixedPoint affine_pic_y = double_to_fixedpoint32(pic_origin.y);

    SignedFixedPoint inverse_i_x = double_to_fixedpoint32(inverse_i.x);
    SignedFixedPoint inverse_i_y = double_to_fixedpoint32(inverse_i.y);
    SignedFixedPoint inverse_j_x = double_to_fixedpoint32(inverse_j.x);
    SignedFixedPoint inverse_j_y = double_to_fixedpoint32(inverse_j.y);

    // get the integral part of the fixed-point numbers by reference (same trick used in wav2 struct)
    short* plane1_left_integer = (short*)(&plane1_left);
    plane1_left_integer++;
    short* plane1_right_integer = (short*)(&plane1_right);
    plane1_right_integer++;
    short* plane2_left_integer = (short*)(&plane2_left);
    plane2_left_integer++;
    short* plane2_right_integer = (short*)(&plane2_right);
    plane2_right_integer++;

    // If part of the bike is out of bounds (maybe check the in-bounds code first as it is simpler)
    if (possibly_out_of_bounds) {
        // For each row,
        while (true) {
            // Get the left render edge max(plane1_left, plane2_left)+1 for safety
            int x1 = *plane1_left_integer;
            int xb = *plane2_left_integer;
            if (xb > x1) {
                x1 = xb;
            }
            x1++;
            // Get the right render edge min(plane1_right, plane2_right)
            int x2 = *plane1_right_integer;
            xb = *plane2_right_integer;
            if (xb < x2) {
                x2 = xb;
            }
            // Extra check to make sure we are drawing on the screen
            if (x1 <= x2 && y < ViewpointHeight) {
                // In our new row, we need to update our x position
                // As we update our x position, we need to adjust the affine_pic x/y position as well using our matrix
                // Extra check to make sure we don't go out of bounds into negative x
                while (x_left > x1 && x_left > 0) {
                    x_left--;
                    affine_pic_x -= inverse_i_x;
                    affine_pic_y -= inverse_i_y;
                }
                // Extra check to make sure we have a positive x position
                while (x_left < x1 || x_left < 0) {
                    x_left++;
                    affine_pic_x += inverse_i_x;
                    affine_pic_y += inverse_i_y;
                }
                unsigned char* pdest = ppic->rows[y];
                pdest += x_left;
                // Extra check - get the maximum length before we go out of bounds on the right
                int length_to_border = ViewpointWidth - x_left;
                int length = x2 - x_left + 1;
                if (length_to_border < length) {
                    length = length_to_border;
                }
                // Render the row! Nice!
                draw_affine_pic_row(transparency, length, pdest, paffine->pixels, affine_pic_x, affine_pic_y,
                                    inverse_i_x, inverse_i_y);
            } else {
                // plane1 represents u and goes from left to right. plane2 represents v and goes from
                // right to left. If plane1_left is to the right of plane2_right, then the two intervals have completely
                // crossed each other and we are done!
                if (x1 > x2 + 1) {
                    return;
                }
            }
            y--;
            // Extra check: End if we go off screen
            if (y < 0) {
                return;
            }
            // Update affine_pic
            affine_pic_x -= inverse_j_x;
            affine_pic_y -= inverse_j_y;
            // Slide plane1 to the right
            plane1_left -= plane1_slope_q;
            plane1_right -= plane1_slope_q;
            // Slide plane2 to the left
            plane2_left -= plane2_slope_q;
            plane2_right -= plane2_slope_q;
        }
    }
    // Entire bike is in-bounds
    else {
        // For each row,
        while (true) {
            // Get the left render edge max(plane1_left, plane2_left)+1 for safety
            int x1 = *plane1_left_integer;
            int xb = *plane2_left_integer;
            if (xb > x1) {
                x1 = xb;
            }
            x1++;
            // Get the right render edge min(plane1_right, plane2_right)
            int x2 = *plane1_right_integer;
            xb = *plane2_right_integer;
            if (xb < x2) {
                x2 = xb;
            }
            if (x1 <= x2) {
                // In our new row, we need to update our x position
                // As we update our x position, we need to adjust the affine_pic x/y position as well using our matrix
                while (x_left > x1) {
                    x_left--;
                    affine_pic_x -= inverse_i_x;
                    affine_pic_y -= inverse_i_y;
                }
                while (x_left < x1) {
                    x_left++;
                    affine_pic_x += inverse_i_x;
                    affine_pic_y += inverse_i_y;
                }
                // Get the row and x offset to where we would like to render in ppic
                unsigned char* pdest = ppic->rows[y];
                pdest += x_left;
                // Render the row! Nice!
                draw_affine_pic_row(transparency, char(x2 - x1 + 1), pdest, paffine->pixels, affine_pic_x, affine_pic_y,
                                    inverse_i_x, inverse_i_y);
            } else {
                // plane1 represents u and goes from left to right. plane2 represents v and goes from
                // right to left. If plane1_left is to the right of plane2_right, then the two intervals have completely
                // crossed each other and we are done!
                if (x1 > x2 + 1) {
                    return;
                }
            }
            // Go to the next row
            y--;
            // Update affine_pic
            affine_pic_x -= inverse_j_x;
            affine_pic_y -= inverse_j_y;
            // Slide plane1 to the right
            plane1_left -= plane1_slope_q;
            plane1_right -= plane1_slope_q;
            // Slide plane2 to the left
            plane2_left -= plane2_slope_q;
            plane2_right -= plane2_slope_q;
        }
    }
}