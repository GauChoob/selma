#include "koveto.h"
#include "adatok.h"
#include "gyuru.h"
#include "pic8.h"
#include "vekt2.h"
#include "w_v.h"
#include "all.h"

// Grass

grass::grass() {
    length = 0;
    for (int i = 0; i < GRASS_MAX_LENGTH; i++) {
        pictures[i] = nullptr;
        is_up[i] = false;
    }
}

// Load a QUP or QDOWN picture into the grass class
void grass::add_grass(pic8* ppic, bool up) {
    if (length >= GRASS_MAX_LENGTH) {
        external_error("Too many grass pictures in lgr file!");
    }
    pictures[length] = ppic;
    is_up[length] = up;
    length += 1;
}

grass::~grass() {
    for (int i = 0; i < GRASS_MAX_LENGTH; i++) {
        if (pictures[i]) {
            delete pictures[i];
            pictures[i] = nullptr;
        }
    }
}

// Generate a heightmap corresponding to how we want to draw a grass polygon, for one line. Return the x position after
// parsing the line
static int parse_line_heightmap(polygon* ppoly, int v1, int v2, int* px0, int x1, int* heightmap,
                                int allocated_heightmap_length, vect2* porigin) {
    if (v1 < 0 || v1 >= ppoly->vertex_count || v2 < 0 || v2 >= ppoly->vertex_count) {
        internal_error("8u9tg4");
    }

    vect2 r1 = ppoly->vertices[v1];
    vect2 r2 = ppoly->vertices[v2];

    // If the line goes towards the left, we don't draw anything
    if (r1.x > r2.x) {
        return x1;
    }

    // Convert coordinates into pixel positions
    int r1xp = (int)((r1.x - porigin->x) * MetersToPixels);
    double r1yp = (-r1.y - porigin->y) * MetersToPixels;
    int r2xp = (int)((r2.x - porigin->x) * MetersToPixels);
    double r2yp = (-r2.y - porigin->y) * MetersToPixels;
    if (r1xp < 0 || r1yp < 0.0 || r2xp < 0 || r2yp < 0.0) {
        internal_error("parse_line_heightmap coordinate out of bounds!");
    }

    if (x1 < 0) {
        // First line of the polygon, initialize values
        x1 = r1xp;
        if (*px0 >= 0) {
            internal_error("parse_line_heightmap initialize px0 invalid");
        }
        *px0 = r1xp;
        heightmap[0] = (int)r1yp;
    }

    // Skip lines of length 0
    if (r1xp >= r2xp) {
        return x1;
    }

    // Skip if we are at the end of our buffer
    if (r1xp - *px0 >= allocated_heightmap_length) {
        return x1;
    }

    // Skip if we've somehow jumped forward to the right (not possible)
    if (x1 < r1xp - 1) {
        return x1;
    }

    for (int x = r1xp; x <= r2xp; x++) {
        // We've doubled back to the left on a previous line; don't overwrite existing line data
        if (x < x1) {
            continue;
        }

        // We've reached the end of our buffer
        if (x - *px0 >= allocated_heightmap_length) {
            return x1;
        }

        // = dy/dx*(x - x1) + y1 (i.e. slope of the line)
        heightmap[x - *px0] = (int)((r2yp - r1yp) * ((double)x - (double)r1xp) / (double)(r2xp - r1xp) + r1yp);
        x1 = x;
    }
    return x1;
}

// Generate a heightmap corresponding to how we want to draw a grass polygon, for an entire polygon
bool create_grass_polygon_heightmap(polygon* ppoly, int* heightmap, int* pheightmap_length, int* px0,
                                    int allocated_heightmap_length, vect2* porigin) {
    // Find the longest horizontal line (to be ignored)
    *pheightmap_length = 0;
    double longest_vertex_length = 0.0;
    int v1 = 0;
    for (int i1 = 0; i1 < ppoly->vertex_count; i1++) {
        int i2 = i1 + 1;
        if (i2 == ppoly->vertex_count) {
            i2 = 0;
        }
        double length = fabs(ppoly->vertices[i1].x - ppoly->vertices[i2].x);
        if (length > longest_vertex_length) {
            v1 = i1;
            longest_vertex_length = length;
        }
    }
    if (longest_vertex_length < 0.0001) {
        return false;
    }

    // Determine if the polygon vertices go counterclockwise or clockwise
    bool polygon_is_counterclockwise = true;
    int v2 = v1 + 1;
    if (v2 == ppoly->vertex_count) {
        v2 = 0;
    }
    if (ppoly->vertices[v1].x < ppoly->vertices[v2].x) {
        polygon_is_counterclockwise = false;
    }

    // Starting from the longest horizontal line, evaluate each line in a counterclockwise direction (i.e. left to
    // right)
    *px0 = -1;
    int x1 = -1;
    for (int i = 0; i < ppoly->vertex_count - 1; i++) {
        if (polygon_is_counterclockwise) {
            v1 += 1;
            if (v1 == ppoly->vertex_count) {
                v1 = 0;
            }
            v2 += 1;
            if (v2 == ppoly->vertex_count) {
                v2 = 0;
            }
        } else {
            v1 -= 1;
            if (v1 < 0) {
                v1 = ppoly->vertex_count - 1;
            }
            v2 -= 1;
            if (v2 < 0) {
                v2 = ppoly->vertex_count - 1;
            }
        }
        int vleft = v1;
        int vright = v2;
        if (!polygon_is_counterclockwise) {
            vleft = v2;
            vright = v1;
        }
        x1 = parse_line_heightmap(ppoly, vleft, vright, px0, x1, heightmap, allocated_heightmap_length, porigin);
    }

    // Set the total length of the polygon and return 1 if we should draw
    if (*px0 < 0) {
        return false;
    }
    *pheightmap_length = x1 - *px0 + 1;
    return true;
}