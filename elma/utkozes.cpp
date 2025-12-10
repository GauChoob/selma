#include "utkozes.h"
#include "adatok.h"
#include "szakasz.h"
#include "vekt2.h"
#include "w_v.h"
#include "all.h"

// Collision

// Check for collision between an object of a certain radius, and a provided line
// If there is a collision, return the 1 and set the point of collision along the line
static bool get_anchor_point(vect2 r, double radius, line* pline, vect2* ppoint) {
    // Get relative position
    vect2 rel = r - pline->r;
    // The closest point of collision between a point and line is always perpendicular to the line
    // Figure out where along the line is the closest point of collision
    // 0 is the start of the line, and pline->length is the end of the line
    double position_along_line = rel * pline->unit_vector;
    if (position_along_line < 0) {
        // We are behind the line
        if (abs(r - pline->r) < radius) {
            // Return the very start of the line
            *ppoint = pline->r;
            return true;
        } else {
            // No collision
            return false;
        }
    }
    if (position_along_line > pline->length) {
        // We are in front of the line
        if (abs(r - (pline->r + pline->unit_vector * pline->length)) < radius) {
            // Return the very end of the line
            *ppoint = pline->r + pline->unit_vector * pline->length;
            return true;
        } else {
            // No collision
            return false;
        }
    }
    // We are neither behind nor in front of the line, so we will collide somewhere in the middle
    // First, make sure we aren't too far away from the line to touch
    vect2 n = rotate_90_degrees(pline->unit_vector);
    double distance = rel * n;
    if (distance < -radius || distance > radius) {
        return false;
    }
    // Calculate where along the line we will touch
    *ppoint = pline->r + pline->unit_vector * position_along_line;
    return true;
}

// Get two points of collision for the wheel/head of interest with a given radius
int get_two_anchor_points(vect2 r, double radius, vect2* ppoint1, vect2* ppoint2, line** ppline1, line** ppline2) {
    // Iterate through all the lines in one collision cell
    *ppline2 = nullptr;
    *ppline1 = nullptr;
    Plines->select_collision_grid_cell(r);
    int anchor_point_count = 0;
    line* pline = nullptr;
    while ((pline = Plines->get_next_line_from_collision_grid_cell()) != nullptr) {
        vect2 point;
        // Check for collision
        if (get_anchor_point(r, radius, pline, &point)) {
            if (anchor_point_count == 2) {
                internal_error("anchor_point_count == 2");
            }
            // Verify our second collision
            if (anchor_point_count == 1) {
                *ppoint2 = point;
                *ppline2 = pline;
                anchor_point_count++;
                if (abs(*ppoint1 - *ppoint2) < TwoPointDiscriminationDistance) {
                    // If the first and second collision are too close together,
                    // Average out the two points and treat it as a single point, then keep searching
                    *ppoint1 = (*ppoint1 + *ppoint2) * 0.5;
                    anchor_point_count = 1;
                    *ppline2 = nullptr;
                } else {
                    // We found a second point, we're done!
                    return anchor_point_count;
                }
            }
            // Store our first collision
            if (anchor_point_count == 0) {
                anchor_point_count++;
                *ppoint1 = point;
                *ppline1 = pline;
            }
        }
    }
    return anchor_point_count;
}
