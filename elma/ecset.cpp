#include "ecset.h"
#include "adatok.h"
#include "anim.h"
#include "edituj.h"
#include "gyuru.h"
#include "koveto.h"
#include "lgrfile.h"
#include "menukep.h"
#include "pic8.h"
#include "szakasz.h"
#include "topol.h"
#include "w_v.h"
#include "all.h"

// Canvas Class

#define GRASS_MINIMUM_HEIGHT 41
#define GRASS_HEIGHTMAP_MAX_LENGTH 10000

#define SKY_TEMPORARY_DISTANCE 10000

canvas* Pcanvas_background; // Background canvas
canvas* Pcanvas_foreground; // Foreground canvas
canvas* Pcanvas_minimap;    // Minimap canvas

static int GrassHeightmap[GRASS_HEIGHTMAP_MAX_LENGTH + 10];

static int ScreenLeftBorderX, ScreenRightBorderX; // pixels
static unsigned char *DefaultBackgroundPointer, *DefaultForegroundPointer;

linked_canvas_segment* ReferenceQgrassSegment; // A linked_canvas_segment with QGRASS texture

static void error_memory() {
    external_error("You do not have enough memory to load this level!",
                   "Try to set the graphics detail to low at the options.");
}

// Get a new unused linked_canvas_segment struct from memory
linked_canvas_segment* canvas::get_new_linked_segment() {
    // We have a large amount of linked_canvas_segments in a list contained in the struct linked_canvas_segment_array
    // Check to see if we've used up all the linked_canvas_segments in our last linked_canvas_segment_array
    int index = linked_segment_array_index;
    if (index >= LINKED_CANVAS_SEGMENT_BLOCK_SIZE) {
        // We used them all up!
        // Reset the counter to 0 and create a new linked_canvas_segment_array
        linked_segment_array_index = 0;
        platest_linked_segment_array->pnext_array = new linked_canvas_segment_array;
        if (!platest_linked_segment_array->pnext_array) {
            error_memory();
        }
        // Let's use the new linked_canvas_segment_array now
        platest_linked_segment_array = platest_linked_segment_array->pnext_array;
        platest_linked_segment_array->pnext_array = nullptr;

        // Let's grab a fresh linked_canvas_segment and return it
        linked_segment_array_index++;
        linked_canvas_segment* plinked_segment = &platest_linked_segment_array->nodes[linked_segment_array_index - 1];
        plinked_segment->distance = 0;
        return plinked_segment;
    }
    // Let's grab a fresh linked_canvas_segment and return it
    linked_segment_array_index++;
    linked_canvas_segment* plinked_segment = &platest_linked_segment_array->nodes[linked_segment_array_index - 1];
    plinked_segment->distance = 0;
    return plinked_segment;
}

// Given the zoom factor MetersToPixels, round a value so it will point to exactly the middle of a pixel
static void quantize(double* pval) {
    *pval = ((int)(MetersToPixels * (*pval)) + 0.5) / MetersToPixels;
    return;
}

// Calculate the dimensions of the level (origin corner position as well as width/height width/height)
void canvas::set_origin_and_size() {
    // Iterate through all the lines and grab the min/max x/y values
    Plines->iterate_all_lines();
    line* pline = Plines->get_next_line();
    if (!pline) {
        internal_error("canvas::set_origin_and_size !pline!");
    }

    double minx = pline->r.x;
    double maxx = pline->r.x;
    double miny = pline->r.y;
    double maxy = pline->r.y;
    while (pline) {
        if (pline->r.x < minx) {
            minx = pline->r.x;
        }
        if (pline->r.x > maxx) {
            maxx = pline->r.x;
        }
        if (pline->r.y < miny) {
            miny = pline->r.y;
        }
        if (pline->r.y > maxy) {
            maxy = pline->r.y;
        }

        // TODO we only need to check x2, y2 (the end of the line)
        // for Verzio Across levels since all polygons are closed loops in Elma
        // so this code is redundant
        if (pline->r.x + pline->v.x < minx) {
            minx = pline->r.x + pline->v.x;
        }
        if (pline->r.x + pline->v.x > maxx) {
            maxx = pline->r.x + pline->v.x;
        }
        if (pline->r.y + pline->v.y < miny) {
            miny = pline->r.y + pline->v.y;
        }
        if (pline->r.y + pline->v.y > maxy) {
            maxy = pline->r.y + pline->v.y;
        }

        pline = Plines->get_next_line();
    }
    if (is_minimap) {
        // Minimap, we don't need to quantize
        // Add a small buffer around the level to avoid crashing from out of bounds
        origin = vect2(minx - 10000 / MetersToPixels, miny - 4000 / MetersToPixels);
        width = (maxx + 10000 / MetersToPixels) - origin.x;
        height = (maxy + 4000 / MetersToPixels) - origin.y;
    } else {
        // Main view, we need to quantize
        // Add a small buffer around the level to avoid crashing from out of bounds
        origin = vect2(minx - 10000 / MetersToPixels, miny - 1000 / MetersToPixels);
        quantize(&origin.x);
        quantize(&origin.y);
        width = (maxx + 10000 / MetersToPixels) - origin.x;
        height = (maxy + 1000 / MetersToPixels) - origin.y;
    }
}

// Add data from one line into the canvas
void canvas::draw_line(line* pline) {
    // Get the line position relative to the origin, converted to pixels
    vect2 r;
    vect2 v;
    r = pline->r - origin;
    r.x = MetersToPixels * r.x;
    r.y = MetersToPixels * r.y;
    v.x = MetersToPixels * pline->v.x;
    v.y = MetersToPixels * pline->v.y;
    if (is_minimap) {
        // Minimap adjustment
        r.x *= 1.0 / MinimapScaleFactor;
        r.y *= 1.0 / MinimapScaleFactor;
        v.x *= 1.0 / MinimapScaleFactor;
        v.y *= 1.0 / MinimapScaleFactor;
    }
    // Quantize to bottom-left corner of pixel
    r.x -= 0.5;
    r.y -= 0.5;

    // Determine whether the line will generate sky or ground texture
    bool line_goes_downwards = v.y < 0.0;

    // If the vector is going in a negative y direction, swap it to go in the positive y direction
    if (v.y < 0.0) {
        r = r + v;
        v = Vect2null - v;
    }

    // Don't draw perfectly horizontal lines
    if (v.y < 0.001) {
        return;
    }
    // Calculate the slope of the line x = ym + b
    int ymax = (int)(r.y + v.y);
    double m = v.x / v.y;
    double dy1 = r.y;
    double dy2 = r.y + v.y;
    double dx1 = r.x;
    double dx2 = r.x + v.x;
    double a = (dx2 * dy1 - dx1 * dy2) / (dy1 - dy2); // slope
    // Add one point of data to the canvas to reach row
    for (int y = (int)(r.y + 1); y <= ymax; y++) {
        // Calculate the x position
        int x = (int)(m * y + a + 1.0);
        // Make sure we aren't out of bounds
        if (y < 10 || y >= pixel_height) {
            internal_error("canvas::draw_line y < 10 || y >= pixel_height!");
        }
        if (x < 10 || x > pixel_width) {
            internal_error("canvas::draw_line x < 10 || x > pixel_width!");
        }
        // Create a new linked_canvas_segment for this new point
        linked_canvas_segment* plinked_segment_new = get_new_linked_segment();
        plinked_segment_new->pnext = nullptr;
        plinked_segment_new->xpos = x;
        if (line_goes_downwards) {
            plinked_segment_new->pixels = PIXELS_DEFAULT_FOREGROUND;
        } else {
            plinked_segment_new->pixels = PIXELS_DEFAULT_BACKGROUND;
        }
        // Append it to the end of the list
        linked_canvas_segment* plinked_segment_row = linked_rows[y];
        if (!plinked_segment_row) {
            internal_error("canvas::draw_line !plinked_segment_row!");
        }
        while (plinked_segment_row->pnext) {
            plinked_segment_row = plinked_segment_row->pnext;
        }
        plinked_segment_row->pnext = plinked_segment_new;
    }
}

// In order to save processing time while in-game, convert references to the default texture
// with a pointer to the raw pixel data, where the linked_canvas_segment is less long than the screen width
void canvas::convert_default_ground_to_pointers() {
    for (int i = 0; i < pixel_height; i++) {
        linked_canvas_segment* plinked_segment = linked_rows[i];
        // Make sure we haven't actually drawn the screen at this point
        int xpos = row_x_positions1[i];
        if (xpos > 100) {
            internal_error("canvas::convert_default_ground_to_pointers xpos > 100!");
        }
        // Convert references
        while (plinked_segment) {
            if (plinked_segment->pixels == PIXELS_DEFAULT_FOREGROUND && plinked_segment->xsize < SCREEN_WIDTH) {
                // Calculate the raw pixel data source position and make the reference
                int x = xpos % Plgr->foreground_original_width;
                int y = i % Plgr->pforeground->getysize();
                plinked_segment->pixels = POINTER_TO_PIXELS(&Plgr->pforeground->rows[y][x]);
            }
            xpos += plinked_segment->xsize;
            plinked_segment = plinked_segment->pnext;
        }
    }
}

// Merge adjacent identical linked_canvas_segments that can be merged without having a change to the visuals
// 1) References to default ground/sky
// 2) References to textures
void canvas::merge_superfluous_adjacent_segments() {
    for (int i = 0; i < pixel_height; i++) {
        bool again = false;
        do {
            again = false;
            linked_canvas_segment* plinked_segment = linked_rows[i];
            while (plinked_segment) {
                linked_canvas_segment* plinked_segment_next = plinked_segment->pnext;
                if (!plinked_segment_next) {
                    break;
                }
                if (!PIXELS_IS_POINTER(plinked_segment->pixels) &&
                    plinked_segment->pixels == plinked_segment_next->pixels) {
                    again = true;
                    plinked_segment->pnext = plinked_segment_next->pnext;
                    plinked_segment->xsize += plinked_segment_next->xsize;
                }
                plinked_segment = plinked_segment->pnext;
            }
        } while (again);
    }
}

// Convert all references to texture ids with pointers to the actual pixel data
// We need to split any linked_canvas_segments that are wider than the screen width because
// textures are only tiled to the width of the screen
void canvas::convert_textures_to_pointers() {
    // OBJDIFF: major - doesn't match, misaligned
    // For each row
    for (int i = 0; i < pixel_height; i++) {
        int xpos = row_x_positions1[i];
        // Make sure we haven't actually drawn the screen at this point
        linked_canvas_segment* plinked_segment = linked_rows[i];
        if (xpos > 100) {
            internal_error("canvas::convert_textures_to_pointers xpos > 100");
        }
        // For each horizontal slice of image data
        while (plinked_segment) {
            int original_node_xsize = plinked_segment->xsize;
            // Convert textures to raw pixel data
            if (PIXELS_IS_TEXTURE(plinked_segment->pixels)) {
                texture* ptexture = &Plgr->textures[PIXELS_TO_TEXTURE(plinked_segment->pixels)];
                pic8* ppic = ptexture->ppic;
                int x = xpos;
                bool first = true;
                int j = original_node_xsize;
                // Split each linked_canvas_segment into multiple linked_canvas_segments, each with a max length of the
                // picture width
                while (j > 0) {
                    if (!first) {
                        linked_canvas_segment* plinked_segment_new = get_new_linked_segment();
                        plinked_segment_new->pnext = plinked_segment->pnext;
                        plinked_segment->pnext = plinked_segment_new;
                        plinked_segment = plinked_segment_new;
                    }
                    first = false;
                    int xsize = j;
                    x %= ptexture->original_width;
                    if (x + xsize > ppic->getxsize()) {
                        xsize = ppic->getxsize() - x;
                    }
                    plinked_segment->xsize = xsize;
                    plinked_segment->pixels = POINTER_TO_PIXELS(&ppic->rows[i % ppic->getysize()][x]);
                    if (!PIXELS_IS_POINTER(plinked_segment->pixels)) {
                        external_error("Memory address is less than " PIXELS_POINTER_START_STRING "!");
                    }
                    x += xsize;
                    j -= xsize;
                }
            }
            xpos += original_node_xsize;
            plinked_segment = plinked_segment->pnext;
        }
    }
}

// Count the number of linked_canvas_segments in one linked list
static int count_linked_segments(linked_canvas_segment* plinked_segment) {
    int count = 0;
    while (plinked_segment) {
        plinked_segment = plinked_segment->pnext;
        count += 1;
    }
    if (count <= 0) {
        internal_error("(canvas) count_linked_segments count <= 0!");
    }
    return count;
}

// Now that we've finalized our canvas data in our linked lists of linked_canvas_segments,
// replace them with a contiguous array of efficient_canvas_segments, which are smaller more memory-efficient structs
void canvas::convert_linked_segments_to_efficient_segments() {
    // Count the total number of linked_canvas_segments
    int count = 0;
    for (int i = 0; i < pixel_height; i++) {
        count += count_linked_segments(linked_rows[i]);
    }

    // Create the equivalent amount of efficient_canvas_segments
    segment_array = new efficient_canvas_segment[count + 10];
    if (!segment_array) {
        error_memory();
    }

    // Copy the data from linked_canvas_segment to efficient_canvas_segment
    int offset = 0;
    // OBJDIFF: moderate - very different but aligned, unwanted loop reference to rows
    for (int i = 0; i < pixel_height; i++) {
        linked_canvas_segment* plinked_segment = linked_rows[i];
        rows[i] = &segment_array[offset];
        row_positions1[i] = rows[i];
        row_positions2[i] = rows[i];
        while (plinked_segment) {
            segment_array[offset].xsize = plinked_segment->xsize;
            segment_array[offset].pixels = plinked_segment->pixels;
            offset += 1;
            plinked_segment = plinked_segment->pnext;
        }
    }
}

// Calculate the pixel position of objects for faster rendering when the level is loaded
void canvas::calculate_object_positions() {
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        object* pobj = Ptop->objects[i];
        if (pobj) {
            if (is_minimap) {
                // Minimap
                pobj->minimap_canvas_x = (int)((pobj->r.x - origin.x) * MetersToPixels / MinimapScaleFactor);
                pobj->minimap_canvas_y = (int)((-pobj->r.y - origin.y) * MetersToPixels / MinimapScaleFactor);
            } else {
                // Main
                pobj->canvas_x = (int)((pobj->r.x - origin.x) * MetersToPixels - (ANIM_WIDTH / 2.0));
                pobj->canvas_y = (int)((-pobj->r.y - origin.y) * MetersToPixels - (ANIM_WIDTH / 2.0));
            }
        }
    }
}

// Paint the slice of pixel data source at position source_x_left-source_x_right onto a single linked_canvas_segment
// pdest located at position dest_x_left. Also provide the distance source_distance, the linked_canvas_segment to
// the left pdest_prev (to possibly merge linked_canvas_segments) and whether the previous call to this
// function was right-aligned, meaning we could merge linked_canvas_segments
linked_canvas_segment* canvas::draw_one_segment(linked_canvas_segment* pdest, pixels_reference source, int dest_x_left,
                                                int source_x_left, int source_x_right, int source_distance,
                                                linked_canvas_segment* pdest_prev, bool* pmergeable_with_prev,
                                                CanvasClipping clipping) {
    if (source == PIXELS_TRANSPARENT) {
        internal_error("canvas::draw_one_segment source is transparent!");
    }
    if (pdest->pixels == PIXELS_TRANSPARENT && clipping != CANVAS_CLIPPING_EMPTY) {
        internal_error("canvas::draw_one_segment",
                       "pdest->pixels == PIXELS_TRANSPARENT && clipping != CANVAS_CLIPPING_EMPTY!");
    }
    // Check to see if the pixels we are pasting have a valid clipping
    // We can skip if we are trying to draw ground clipping onto sky, for example
    bool skip = false;
    int dest_distance = pdest->distance;
    if (clipping == CANVAS_CLIPPING_GROUND) {
        // Default ground/sky has a distance of 1000000
        if (pdest->pixels == PIXELS_DEFAULT_FOREGROUND) {
            dest_distance = 1000000;
        }
        if (pdest->pixels == PIXELS_DEFAULT_BACKGROUND) {
            skip = true;
        }
    } else if (clipping == CANVAS_CLIPPING_SKY) {
        // Sky clipping temporarily has a distance of +SKY_TEMPORARY_DISTANCE because we draw ground first, and we never
        // want sky clipping to draw on top of ground clipping
        source_distance += SKY_TEMPORARY_DISTANCE;
        if (pdest->pixels == PIXELS_DEFAULT_FOREGROUND) {
            skip = true;
        }
        if (pdest->pixels == PIXELS_DEFAULT_BACKGROUND) {
            dest_distance = 1000000;
        }
    } else if (clipping == CANVAS_CLIPPING_UNCLIPPED) {
        if (pdest->pixels == PIXELS_DEFAULT_FOREGROUND || pdest->pixels == PIXELS_DEFAULT_BACKGROUND) {
            dest_distance = 1000000;
        }
    } else if (clipping == CANVAS_CLIPPING_EMPTY) {
        if (pdest->pixels == PIXELS_DEFAULT_FOREGROUND || pdest->pixels == PIXELS_DEFAULT_BACKGROUND) {
            internal_error("canvas::draw_one_segment clipping == CANVAS_CLIPPING_EMPTY, but pdest has ground/sky!");
        }
        if (pdest->pixels == PIXELS_TRANSPARENT) {
            dest_distance = 1000000;
        }
    }

    // Okay, so we've decided that we want to draw it, if the distance is closer
    if (!skip && source_distance < dest_distance) {
        // Let's add the new data. We need to see if we are overwriting the entire linked_canvas_segment, or only part
        // of it
        int dest_x_right = dest_x_left + pdest->xsize - 1;
        if (source_x_left < dest_x_left) {
            source_x_left = dest_x_left;
        }
        if (source_x_right > dest_x_right) {
            source_x_right = dest_x_right;
        }
        if (source_x_right < dest_x_left || source_x_left > dest_x_right) {
            internal_error("canvas::draw_one_segment source_x_right < dest_x_left || source_x_left > dest_x_right!");
        }
        if (dest_x_left != source_x_left && dest_x_right == source_x_right) {
            // Case 1: Right-aligned. Split the linked_canvas_segment in two.
            linked_canvas_segment* pdest_right = get_new_linked_segment();
            pdest_right->pixels = source;
            pdest_right->distance = source_distance;
            int insertion_xsize = source_x_right - source_x_left + 1;
            pdest_right->xsize = insertion_xsize;
            pdest_right->pnext = pdest->pnext;
            pdest->pnext = pdest_right;
            pdest->xsize -= insertion_xsize;
            *pmergeable_with_prev = true;
            return pdest_right;
        }
        if (dest_x_left == source_x_left && dest_x_right != source_x_right) {
            // Case 2: Left aligned
            if (!pdest_prev) {
                internal_error("case 2 pdest_prev missing!");
            }
            if (!*pmergeable_with_prev) {
                // Check if left linked_canvas_segment is a matching texture, in which case we merge with the previous
                // linked_canvas_segment
                if (pdest_prev->distance == source_distance && !PIXELS_IS_POINTER(pdest_prev->pixels) &&
                    pdest_prev->pixels == source) {
                    *pmergeable_with_prev = true;
                }
            }
            if (*pmergeable_with_prev) {
                // Merge with previous linked_canvas_segment (which was right-aligned)
                int insertion_xsize = source_x_right - source_x_left + 1;
                pdest_prev->xsize += insertion_xsize;
                pdest->xsize -= insertion_xsize;
                if (PIXELS_IS_POINTER(pdest->pixels)) {
                    pdest->pixels += insertion_xsize;
                }
                *pmergeable_with_prev = false;
                return pdest;
            } else {
                // Split the linked_canvas_segment in two
                linked_canvas_segment* pdest_left = get_new_linked_segment();
                pdest_prev->pnext = pdest_left;
                pdest_left->pixels = source;
                int insertion_xsize = source_x_right - source_x_left + 1;
                pdest_left->xsize = insertion_xsize;
                pdest_left->distance = source_distance;
                pdest_left->pnext = pdest;
                pdest->xsize -= insertion_xsize;
                // OBJDIFF: minor - slight difference in calculation - ?use ?pdest_left->xsize instead of
                // insertion_size?
                if (PIXELS_IS_POINTER(pdest->pixels)) {
                    pdest->pixels += insertion_xsize;
                }
                *pmergeable_with_prev = false;
                return pdest;
            }
        }
        if (dest_x_left == source_x_left && dest_x_right == source_x_right) {
            // Case 3: Left and right aligned
            if (!pdest_prev) {
                internal_error("case 3 pdest_prev missing!");
            }
            if (!*pmergeable_with_prev) {
                // Check if left linked_canvas_segment is a texture, in which case we merge
                if (pdest_prev->distance == source_distance && !PIXELS_IS_POINTER(pdest_prev->pixels) &&
                    pdest_prev->pixels == source) {
                    *pmergeable_with_prev = true;
                }
            }
            if (*pmergeable_with_prev) {
                // Merge with the previous linked_canvas_segment (delete the current linked_canvas_segment)
                pdest_prev->xsize += pdest->xsize;
                pdest_prev->pnext = pdest->pnext;
                *pmergeable_with_prev = true;
                return pdest_prev;
            } else {
                // Replace the current linked_canvas_segment with the new data
                pdest->pixels = source;
                pdest->distance = source_distance;
                *pmergeable_with_prev = true;
                return pdest;
            }
        }
        if (dest_x_left != source_x_left && dest_x_right != source_x_right) {
            // Case 4: Neither aligned - split into 3 linked_canvas_segments
            linked_canvas_segment* pdest_middle = get_new_linked_segment();
            linked_canvas_segment* pdest_right = get_new_linked_segment();
            // OBJDIFF: minor - insigificant change but misaligns stack
            int insertion_xsize = source_x_right - source_x_left + 1;
            pdest_middle->pixels = source;
            pdest_middle->xsize = insertion_xsize;
            pdest_middle->distance = source_distance;
            pdest_middle->pnext = pdest_right;
            pdest_right->xsize = dest_x_right - source_x_right;
            if (PIXELS_IS_POINTER(pdest->pixels)) {
                pdest_right->pixels = pdest->pixels - dest_x_left + source_x_right + 1;
            } else {
                pdest_right->pixels = pdest->pixels;
            }
            pdest_right->distance = pdest->distance;
            pdest_right->pnext = pdest->pnext;
            pdest->xsize -= pdest_right->xsize + pdest_middle->xsize;
            pdest->pnext = pdest_middle;
            *pmergeable_with_prev = false;
            return pdest_right;
        }
        internal_error("canvas::draw_one_segment invalid case!");
        return nullptr;
    }
    *pmergeable_with_prev = false;
    return pdest;
}

// Draw a horizontal slice of an image (no transparency allowed) into the canvas
void canvas::draw_pixels(pixels_reference source, int source_distance, int x_left, int x_right, int y,
                         CanvasClipping clipping) {
    linked_canvas_segment* pdest = linked_rows[y];
    int xpos = row_x_positions1[y];
    if (xpos > 10) {
        internal_error("canvas::draw_pixels xpos > 10!");
    }
    // OBJDIFF: medium - this loop has small binary differences
    // Traverse the linked list until we find the first linked_canvas_segment onto which we will draw
    linked_canvas_segment* pdest_prev = nullptr;
    int right_edge = xpos + pdest->xsize;
    while (right_edge - 1 < x_left) {
        pdest_prev = pdest;
        pdest = pdest->pnext;
        xpos = right_edge;
        if (!pdest) {
            internal_error("canvas::draw_pixels !plinked_segment (1)!");
        }
        right_edge = pdest->xsize + xpos;
    }
    // Draw the data, one linked_canvas_segment at a time
    bool mergeable_with_prev = false;
    while (true) {
        // Check for out of range
        if (!pdest) {
            internal_error("canvas::draw_pixels !plinked_segment (2)!");
        }
        int x1 = xpos;
        int x2 = xpos + pdest->xsize - 1;
        if (x_right < x1) {
            internal_error("canvas::draw_pixels source_x_right < x1!");
        }
        x2 += 1;
        int done = 0;
        if (x2 > x_right) {
            done = 1;
        }
        // Offset the source data if it is a pointer to pixel data
        pixels_reference next_pixelek = source;
        if (PIXELS_IS_POINTER(next_pixelek)) {
            int left_skip = 0;
            if (x_left > x1) {
                left_skip = x_left - x1;
            }
            next_pixelek += pdest->xsize - left_skip;
        }
        // Draw onto one linked_canvas_segment
        linked_canvas_segment* next_pmd = pdest->pnext;
        int next_xpos = xpos + pdest->xsize;
        pdest_prev = draw_one_segment(pdest, source, x1, x_left, x_right, source_distance, pdest_prev,
                                      &mergeable_with_prev, clipping);
        if (done) {
            return;
        }
        xpos = next_xpos;
        source = next_pixelek;
        pdest = next_pmd;
    }
}

// Count the consecutive number of transparent pixels at the position, up to xsize
int count_consecutive_transparent_pixels(int x, int width, unsigned char* prow, unsigned char transparency) {
    int count = 0;
    while (x < width) {
        if (prow[x] != transparency) {
            return count;
        }
        x += 1;
        count += 1;
    }
    return count;
}

// Count the consecutive number of solid pixels at the position, up to xsize
int count_consecutive_solid_pixels(int x, int width, unsigned char* prow, unsigned char transparency) {
    int count = 0;
    while (x < width) {
        if (prow[x] == transparency) {
            return count;
        }
        x += 1;
        count += 1;
    }
    return count;
}

// Draw a texture/mask onto the canvas
void canvas::draw_texture(sprite* psp, int texture_index, int mask_index, CanvasClipping clipping) {
    // Calculate pixel position
    int x = (int)((psp->r.x - origin.x) * MetersToPixels);
    int y = (int)((-psp->r.y - origin.y) * MetersToPixels);
    // OBJDIFF medium: variables are loaded slightly differently here
    int distance = psp->distance;
    mask* pmask = &Plgr->masks[mask_index];
    if (x < 120 || x + pmask->width >= pixel_width - 50) {
        return;
    }
    // Draw the mask
    int offset = 0;
    for (int i = pmask->height; i > 0; i--) {
        int j = 0;
        while (pmask->compressed_data[offset].type != MASK_ENCODING_END_OF_LINE) {
            if (pmask->compressed_data[offset].type == MASK_ENCODING_SOLID) {
                draw_pixels(TEXTURE_TO_PIXELS(texture_index), distance, x + j,
                            x + j + pmask->compressed_data[offset].length - 1, y, clipping);
            }
            j += pmask->compressed_data[offset].length;
            offset += 1;
        }
        offset += 1;
        y -= 1;
    }
}

// Draw all the pictures (sprite, texture/masks) onto the canvas
void canvas::draw_sprites(CanvasClipping clipping) {
    for (int spritei = 0; spritei < TOPOL_MAX_SPRITES; spritei++) {
        // Only draw the selected clipping
        sprite* psp = Ptop->sprites[spritei];
        if (!psp) {
            return;
        }
        if (clipping == CANVAS_CLIPPING_GROUND && psp->clipping != CLIP_GROUND) {
            continue;
        }
        if (clipping == CANVAS_CLIPPING_SKY && psp->clipping != CLIP_SKY) {
            continue;
        }
        if (clipping == CANVAS_CLIPPING_UNCLIPPED && psp->clipping != CLIP_UNCLIPPED) {
            continue;
        }
        if (!psp->picture_name[0]) {
            // Texture/Mask combo
            if (!psp->texture_name[0] || !psp->mask_name[0]) {
                continue;
            }
            int texture_index = Plgr->get_texture_index(psp->texture_name);
            if (texture_index < 0) {
                internal_error("draw_sprites texture_index < 0");
            }
            int mask_index = Plgr->get_mask_index(psp->mask_name);
            if (mask_index < 0) {
                internal_error("draw_sprites mask_index < 0");
            }
            draw_texture(psp, texture_index, mask_index, clipping);
        } else {
            // Sprite
            if (psp->texture_name[0] || psp->mask_name[0]) {
                internal_error("draw_sprites too many names");
            }
            int picture_index = Plgr->get_picture_index(psp->picture_name);
            if (picture_index < 0) {
                internal_error("draw_sprites picture_index < 0");
            }
            // OBJDIFF: major - didn't bother to align this part of code
            // Below code is very similar to draw_texture
            picture* ppicture = &Plgr->pictures[picture_index];
            int x = (int)((psp->r.x - origin.x) * MetersToPixels);
            int y = (int)((-psp->r.y - origin.y) * MetersToPixels);
            int ysize = ppicture->height;
            int distance = psp->distance;
            if (x < 120 || x + ppicture->width >= pixel_width - 50) {
                // TODO should probably be continue instead of return
                return;
            }
            unsigned char* pdata = ppicture->compressed_data;
            if (!PIXELS_IS_POINTER(pdata)) {
                external_error("Memory address is less than " PIXELS_POINTER_START_STRING " (987)!");
            }
            int offset = 0;
            if (ysize <= 0) {
                continue;
            }
            for (int i = ysize, ycur = y; i > 0; i--, ycur--) {
                int j = 0;
                while (true) {
                    int skip = (pdata[offset] << 8) + pdata[offset + 1];
                    offset += 2;
                    if (skip > LGR_PICTURE_MAX_LENGTH) {
                        // End of line
                        break;
                    }
                    j += skip;
                    int count = (pdata[offset] << 8) + pdata[offset + 1];
                    offset += 2;
                    if (ycur >= 0 && ycur < pixel_height) {
                        draw_pixels(POINTER_TO_PIXELS(&pdata[offset]), distance, x + j, x + j + count - 1, ycur,
                                    clipping);
                    }
                    j += count;
                    offset += count;
                }
            }
        }
    }
}

// Draw the qgrass texture on top of one QUP/QDOWN image
// This function is not very efficient because we do all the calculations for every QUP/QDOWN image in the level
void canvas::draw_qgrass_texture(grass* pgrass, int qupdown_index, int x, int y, CanvasClipping clipping) {
    if (!BufferMain) {
        internal_error("draw_qgrass_texture !BufferMain");
    }
    // Grab the QGRASS texture
    int texture_index = Plgr->get_texture_index("qgrass");
    if (texture_index < 0) {
        internal_error("draw_qgrass_texture texture_index < 0");
    }

    // Grab the QUP/QDOWN image
    pic8* ppic = pgrass->pictures[qupdown_index];
    int xsize = ppic->getxsize();
    int ysize = ppic->getysize();
    unsigned char transparency = ppic->gpixel(0, 0);
    // Initialize picture buffer
    for (int i = 0; i < ysize; i++) {
        for (int j = 0; j < xsize; j++) {
            BufferMain->ppixel(j, i, 0);
        }
    }
    // Calculate mask
    for (int j = 0; j < xsize; j++) {
        int i = 0;
        while (i < ysize) {
            if (ppic->gpixel(j, i) != transparency) {
                break;
            }
            BufferMain->ppixel(j, i, 1);
            i++;
        }
    }
    // Draw
    for (int i = 0; i < ysize; i++) {
        int j = 0;
        unsigned char* prow = BufferMain->rows[ysize - i - 1];
        while (j < xsize) {
            int skip = count_consecutive_transparent_pixels(j, xsize, prow, 0);
            j += skip;
            if (j >= xsize) {
                break;
            }
            int count = count_consecutive_solid_pixels(j, xsize, prow, 0);
            if (count <= 0) {
                internal_error("draw_qgrass_texture count <= 0");
            }
            draw_pixels(TEXTURE_TO_PIXELS(texture_index), 600, x + j, x + j + count - 1, y + i, clipping);
            j += count;
        }
    }
    // Add 20 pixels of height to grass
    for (int i = 0; i < 20; i++) {
        draw_pixels(TEXTURE_TO_PIXELS(texture_index), 600, x, x + xsize - 1, y + ysize + i, clipping);
    }
}

// Draw one QUP/QDOWN image
void canvas::draw_qupdown(grass* pgrass, int qupdown_index, int x, int y, CanvasClipping clipping) {
    pic8* ppic = pgrass->pictures[qupdown_index];
    int xsize = ppic->getxsize();
    int ysize = ppic->getysize();
    unsigned char transparency = ppic->gpixel(0, 0);
    if (pgrass->is_up[qupdown_index]) {
        // Slide image down by 20
        y = y -= 20;
    } else {
        // Slide image down by 20, then down again by the slope
        int slope = ysize - GRASS_MINIMUM_HEIGHT;
        y = y - 20 - slope;
    }
    // Draw upside down
    for (int i = 0; i < ysize; i++) {
        int j = 0;
        unsigned char* prow = ppic->rows[ysize - i - 1];
        while (j < xsize) {
            int skip = count_consecutive_transparent_pixels(j, xsize, prow, transparency);
            j += skip;
            if (j >= xsize) {
                break;
            }
            int count = count_consecutive_solid_pixels(j, xsize, prow, transparency);
            if (count <= 0) {
                internal_error("draw_qupdown count <= 0");
            }
            draw_pixels(POINTER_TO_PIXELS(&prow[j]), 600, x + j, x + j + count - 1, y + i, clipping);
            j += count;
        }
    }
    // Draw the QGRASS image on top of the QUP/QDOWN
    if (xsize <= SCREEN_WIDTH && ysize <= SCREEN_HEIGHT) {
        draw_qgrass_texture(pgrass, qupdown_index, x, y, clipping);
    }
}

// Draw one grass polygon based on the heightmap data
void canvas::draw_grass_polygon(grass* pgrass, int* pheightmap, int heightmap_length, int x0, CanvasClipping clipping) {
    if (heightmap_length < 1) {
        return;
    }
    int x = x0;
    int y = pheightmap[0];
    while (true) {
        // Let's pick the best matching QUP/QDOWN
        if (x >= x0 + heightmap_length) {
            return;
        }
        int best_score = 10000;
        int best_index = -1;
        int best_slope = 0;
        for (int i = 0; i < pgrass->length; i++) {
            // Check each QUP/QDOWN image and choose the one with the smallest y-offset from the desired height
            int slope = pgrass->pictures[i]->getysize();
            if (slope < GRASS_MINIMUM_HEIGHT) {
                char tmp[60];
                sprintf(tmp, "picture's y size is less than %d!", GRASS_MINIMUM_HEIGHT);
                external_error("In grass picture ", tmp);
            }
            slope -= GRASS_MINIMUM_HEIGHT;
            if (!pgrass->is_up[i]) {
                slope *= -1;
            }
            int xsize = pgrass->pictures[i]->getxsize();
            int target_y;
            int target_x = x + xsize;
            if (target_x >= x0 + heightmap_length) {
                target_y = pheightmap[heightmap_length - 1];
            } else {
                target_y = pheightmap[target_x - x0];
            }
            int score = abs((y + slope) - target_y);
            if (score < best_score) {
                best_score = score;
                best_index = i;
                best_slope = slope;
            }
        }
        // Draw the best matching QUP/QDOWN
        if (best_index < 0) {
            internal_error("draw_grass_polygon best_index < 0");
        }
        draw_qupdown(pgrass, best_index, x, y, clipping);
        x += pgrass->pictures[best_index]->getxsize();
        y += best_slope;
    }
}

// Draw all the grass polygons
void canvas::draw_grass_polygons(CanvasClipping clipping) {
    // Only if the lgr has the right assets
    if (!Plgr->has_grass) {
        return;
    }
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        // Make sure we are drawing a grass polygon onto the ground
        polygon* ppoly = Ptop->polygons[i];
        if (!ppoly) {
            return;
        }
        if (!ppoly->is_grass) {
            continue;
        }
        if (clipping == CANVAS_CLIPPING_SKY || clipping == CANVAS_CLIPPING_UNCLIPPED) {
            continue;
        }
        // Calculate the grass heightmap
        grass* pgrass = Plgr->pgrass;
        int heightmap_length = 0;
        int x0 = 0;
        bool draw_grass = create_grass_polygon_heightmap(ppoly, GrassHeightmap, &heightmap_length, &x0,
                                                         GRASS_HEIGHTMAP_MAX_LENGTH, &origin);
        if (draw_grass) {
            // Draw the grass polygon
            if (heightmap_length > GRASS_HEIGHTMAP_MAX_LENGTH) {
                internal_error("draw_grass_polygons heightmap_length > GRASS_HEIGHTMAP_MAX_LENGTH");
            }
            draw_grass_polygon(pgrass, GrassHeightmap, heightmap_length, x0, clipping);
        }
    }
}

// Draw immutable objects into the minimap canvas. This is only the killer.
void canvas::draw_killers() {
    if (!is_minimap) {
        return;
    }
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        object* pobj = Ptop->objects[i];
        if (!pobj) {
            return;
        }
        if (pobj->type != TYPE_KILLER) {
            continue;
        }
        // Draw killer
        pixels_reference pixels = POINTER_TO_PIXELS(Plgr->minimap_killer_palette_id);
        int distance = 499;
        // Draw a 3x3 square
        double meters_to_minimap_pixels = MetersToPixels / MinimapScaleFactor;
        int x = (int)((pobj->r.x - origin.x) * meters_to_minimap_pixels);
        int y = (int)((-pobj->r.y - origin.y) * meters_to_minimap_pixels);
        int x_right = x + 1;
        int x_left = x - 1;
        draw_pixels(pixels, distance, x_left, x_right, y - 1, CANVAS_CLIPPING_UNCLIPPED);
        draw_pixels(pixels, distance, x_left, x_left, y, CANVAS_CLIPPING_UNCLIPPED);
        draw_pixels(pixels, distance, x_right, x_right, y, CANVAS_CLIPPING_UNCLIPPED);
        draw_pixels(pixels, distance, x_left, x_right, y + 1, CANVAS_CLIPPING_UNCLIPPED);
    }
}

// In the function draw_one_segment, we added SKY_TEMPORARY_DISTANCE distance to all sky graphics
// Let's now subtract this SKY_TEMPORARY_DISTANCE distance as we need now need the true distance to render unclipped
// graphics
void canvas::adjust_sky_distance() {
    for (int i = 0; i < pixel_height; i++) {
        linked_canvas_segment* plinked_segment = linked_rows[i];
        while (plinked_segment) {
            if (plinked_segment->distance >= SKY_TEMPORARY_DISTANCE) {
                plinked_segment->distance -= SKY_TEMPORARY_DISTANCE;
            }
            plinked_segment = plinked_segment->pnext;
        }
    }
}

// Originally linked_canvas_segment contained the pixel x position. We now convert it to contain the width of the
// linked_canvas_segment
static int xpos_to_xsize(linked_canvas_segment* plinked_segment) {
    int xpos = plinked_segment->xpos;
    while (plinked_segment) {
        if (plinked_segment->pnext) {
            plinked_segment->xsize = plinked_segment->pnext->xpos - plinked_segment->xpos;
        } else {
            // Very last linked_canvas_segment
            plinked_segment->xsize = 1000000;
        }
        plinked_segment = plinked_segment->pnext;
    }
    return xpos;
}

// Sort and process a linked list of linked_canvas_segments (only with default ground/sky)
// 1) Sort the linked list by xpos
// 2) Merge linked_canvas_segments at the same xpos (ground + sky destroy each other, identical such as ground + ground
// destroys one) 3) Merge two adjacent identical linked_canvas_segments (e.g. ground + ground in a row)
static void sort_xpos_and_merge(linked_canvas_segment* plinked_segment) {
    int count = 0;
    linked_canvas_segment* pcounter = plinked_segment;
    while (pcounter) {
        pcounter = pcounter->pnext;
        count++;
    }
    if (count <= 0) {
        internal_error("(canvas) sort_xpos_and_merge count <= 0!");
    }
    if (count < 2) {
        return;
    }
    // Bubble sort - TODO would be nice to use a faster linked list sorting algorithm
    for (int i = 0; i < count + 2; i++) {
        linked_canvas_segment* pcur = plinked_segment->pnext;
        while (pcur->pnext) {
            linked_canvas_segment* pnext = pcur->pnext;
            if (pcur->xpos > pnext->xpos) {
                // Swap xpos and pixels
                int xpos = pcur->xpos;
                pcur->xpos = pnext->xpos;
                pnext->xpos = xpos;
                pixels_reference pixels = pcur->pixels;
                pcur->pixels = pnext->pixels;
                pnext->pixels = pixels;
            }
            pcur = pnext;
        }
    }

    // Merge elements at the same position
    linked_canvas_segment* pprev = plinked_segment;
    linked_canvas_segment* pcur = plinked_segment->pnext;
    linked_canvas_segment* pnext = plinked_segment->pnext->pnext;
    while (pnext) {
        if (pcur->xpos == pnext->xpos) {
            if (pcur->pixels == pnext->pixels) {
                // Delete pnext
                pcur->pnext = pnext->pnext;
            } else {
                // Delete pcur and pnext
                pprev->pnext = pnext->pnext;
            }
            // Reset from beginning
            pcur = plinked_segment->pnext;
            pprev = plinked_segment;
            if (!pcur) {
                return;
            }
        } else {
            // Next linked_canvas_segment
            pprev = pcur;
            pcur = pnext;
        }
        pnext = pcur->pnext;
    }

    // Merge identical adjacent elements
    pcur = plinked_segment;
    while (pcur->pnext) {
        pnext = pcur->pnext;
        if (pcur->pixels == pnext->pixels) {
            // Delete pnext
            pcur->pnext = pnext->pnext;
            // Reset from beginning
            pcur = plinked_segment;
        } else {
            // Next linked_canvas_segment
            pcur = pnext;
        }
    }
}

// Create a canvas
canvas::canvas(bool minimap) {
    // Initialize
    is_minimap = minimap;
    for (int i = 0; i < CANVAS_MAX_HEIGHT; i++) {
        linked_rows[i] = nullptr;
        rows[i] = nullptr;
        row_x_positions1[i] = 0;
        row_x_positions2[i] = 0;
        row_positions1[i] = nullptr;
        row_positions2[i] = nullptr;
    }
    platest_linked_segment_array = nullptr;
    plinked_segment_array = nullptr;
    linked_segment_array_index = 0;
    segment_array = nullptr;
    height = 0.0;
    width = 0.0;
    pixel_height = 0;
    pixel_width = 0;

    // Make sure we have the level and lines
    if (!Ptop || !Plines) {
        internal_error("canvas::canvas !Ptop || !Plines!");
    }

    // Create the first linked_canvas_segment_array from which we will grab linked_canvas_segments
    plinked_segment_array = new linked_canvas_segment_array;
    if (!plinked_segment_array) {
        internal_error("out of memory canvas::canvas!");
    }
    plinked_segment_array->pnext_array = nullptr;
    platest_linked_segment_array = plinked_segment_array;

    // Set the level size
    set_origin_and_size();
    if (is_minimap) {
        pixel_width = (int)(width * (MetersToPixels / MinimapScaleFactor));
        pixel_height = (int)(height * (MetersToPixels / MinimapScaleFactor));
    } else {
        pixel_width = (int)(width * MetersToPixels);
        pixel_height = (int)(height * MetersToPixels);
    }
    if (pixel_height - 10 > CANVAS_MAX_HEIGHT) {
        internal_error("canvas::canvas pixel_height-10 > CANVAS_MAX_HEIGHT!");
    }

    // Initialize one linked_canvas_segment as the base value for each linked lists corresponding to one row
    for (int i = 0; i < pixel_height; i++) {
        linked_canvas_segment* plinked_segment = get_new_linked_segment();
        linked_rows[i] = plinked_segment;
        linked_rows[i]->pnext = nullptr;
        linked_rows[i]->xpos = 1;
        linked_rows[i]->distance = 0;
        linked_rows[i]->pixels = PIXELS_DEFAULT_FOREGROUND;
    }

    // Draw all the line data
    Plines->iterate_all_lines();
    line* pline = Plines->get_next_line();
    if (!pline) {
        internal_error("canvas::canvas Plines no lines!");
    }
    while (pline) {
        draw_line(pline);
        pline = Plines->get_next_line();
    }

    // Process the line data and convert linked_canvas_segments from xpos to xsize
    for (int i = 0; i < pixel_height; i++) {
        sort_xpos_and_merge(linked_rows[i]);
        row_x_positions1[i] = row_x_positions2[i] = xpos_to_xsize(linked_rows[i]);
    }

    // Handle high quality graphics
    if (!is_minimap && State->highquality) {
        // Draw ground graphics
        draw_sprites(CANVAS_CLIPPING_GROUND);
        draw_grass_polygons(CANVAS_CLIPPING_GROUND);
        // Draw sky graphics
        draw_sprites(CANVAS_CLIPPING_SKY);
        // Fix the distance for sky graphics
        adjust_sky_distance();
        // Draw unclipped graphics
        draw_sprites(CANVAS_CLIPPING_UNCLIPPED);
    }

    // Draw the killer onto the minimap
    draw_killers();
    return;
}

// Create a copy of an canvas (for foreground graphics)
canvas::canvas(canvas* pold_canvas) {
    // Initialize
    for (int i = 0; i < CANVAS_MAX_HEIGHT; i++) {
        linked_rows[i] = nullptr;
        rows[i] = nullptr;
        row_x_positions1[i] = 0;
        row_x_positions2[i] = 0;
        row_positions1[i] = nullptr;
        row_positions2[i] = nullptr;
    }
    platest_linked_segment_array = nullptr;
    plinked_segment_array = nullptr;
    linked_segment_array_index = 0;
    segment_array = nullptr;
    is_minimap = false;
    height = 0.0;
    width = 0.0;
    pixel_height = 0;
    pixel_width = 0;

    // Make sure we have the level and lines
    if (!Ptop || !Plines) {
        internal_error("canvas::canvas !Ptop || !Plines!");
    }

    // Create the first linked_canvas_segment_array from which we will grab linked_canvas_segments
    plinked_segment_array = new linked_canvas_segment_array;
    if (!plinked_segment_array) {
        internal_error("out of memory canvas::canvas!");
    }
    plinked_segment_array->pnext_array = nullptr;
    platest_linked_segment_array = plinked_segment_array;

    // Copy the canvas dimensions from the reference canvas
    origin = pold_canvas->origin;
    width = pold_canvas->width;
    height = pold_canvas->height;
    pixel_width = pold_canvas->pixel_width;
    pixel_height = pold_canvas->pixel_height;

    // Initialize one linked_canvas_segment as the base value for each linked lists corresponding to one row
    for (int i = 0; i < pixel_height; i++) {
        row_x_positions2[i] = row_x_positions1[i] = 1;
        linked_canvas_segment* plinked_segment = get_new_linked_segment();
        linked_rows[i] = plinked_segment;
        linked_rows[i]->pnext = nullptr;
        linked_rows[i]->xsize = 1000000;
        linked_rows[i]->distance = 0;
        linked_rows[i]->pixels = PIXELS_TRANSPARENT;
    }

    // We leave the canvas blank
    return;
}

canvas::~canvas() {
    if (plinked_segment_array) {
        internal_error("canvas::~canvas plinked_segment_array");
    }
    if (!segment_array) {
        internal_error("canvas::~canvas !segment_array!");
    }
    delete segment_array;
    segment_array = nullptr;
    return;
}

// Once we don't need the linked_canvas_segments anymore, free up all the memory
void canvas::delete_linked_segments() {
    if (!plinked_segment_array) {
        internal_error("canvas::delete_linked_segments !plinked_segment_array!");
    }
    linked_canvas_segment_array* parray = plinked_segment_array;
    while (parray) {
        linked_canvas_segment_array* pnext = parray->pnext_array;
        delete parray;
        parray = pnext;
    }
    plinked_segment_array = nullptr;
    for (int i = 0; i < CANVAS_MAX_HEIGHT; i++) {
        linked_rows[i] = nullptr;
    }
}

// Render one row of canvas data onto the screen
// Identical to render_row2, except using 1 variables
void canvas::render_row1(unsigned char* pdest, int y) {
    // First, find the efficient_canvas_segment corresponding to the left of the screen
    efficient_canvas_segment* psource = row_positions1[y];
    int xpos = row_x_positions1[y];
    // Search leftwards, using efficient_canvas_segment left border
    while (xpos > ScreenLeftBorderX) {
        psource -= 1;
        xpos -= psource->xsize;
    }
    // Search rightwards, using efficient_canvas_segment right border
    while (xpos + psource->xsize <= ScreenLeftBorderX) {
        xpos = xpos + psource->xsize;
        psource += 1;
    }
    // Save the position of the current efficient_canvas_segment as next frame we will likely use the same
    // efficient_canvas_segment again
    row_positions1[y] = psource;
    row_x_positions1[y] = xpos;

    // If the entire row is a single efficient_canvas_segment, just paste it
    int offset = ScreenLeftBorderX - xpos;
    if (xpos + psource->xsize > ScreenRightBorderX) {
        int length = ScreenRightBorderX - xpos + 1;
        if (PIXELS_IS_POINTER(psource->pixels)) {
            memcpy(pdest, PIXELS_TO_POINTER(psource->pixels) + ScreenLeftBorderX - xpos, length - offset);
        } else if (psource->pixels == PIXELS_DEFAULT_BACKGROUND) {
            memcpy(pdest, DefaultBackgroundPointer, length - offset);
        } else if (psource->pixels == PIXELS_DEFAULT_FOREGROUND) {
            memcpy(pdest, DefaultForegroundPointer, length - offset);
        }
        return;
    }

    // Otherwise we need to split the situation into the first efficient_canvas_segment and the remaining
    // efficient_canvas_segments First efficient_canvas_segment: might not be left-aligned
    int length = psource->xsize - offset;
    if (PIXELS_IS_POINTER(psource->pixels)) {
        memcpy(pdest, PIXELS_TO_POINTER(psource->pixels) + ScreenLeftBorderX - xpos, length);
    } else if (psource->pixels == PIXELS_DEFAULT_BACKGROUND) {
        memcpy(pdest, DefaultBackgroundPointer, length);
    } else if (psource->pixels == PIXELS_DEFAULT_FOREGROUND) {
        memcpy(pdest, DefaultForegroundPointer, length);
    }
    xpos += psource->xsize;
    psource += 1;
    pdest += length;

    // Remaining efficient_canvas_segments:
    while (xpos <= ScreenRightBorderX) {
        if (xpos + psource->xsize > ScreenRightBorderX) {
            // Last efficient_canvas_segment: might not be right-aligned
            if (PIXELS_IS_POINTER(psource->pixels)) {
                memcpy(pdest, PIXELS_TO_POINTER(psource->pixels), ScreenRightBorderX - xpos + 1);
                return;
            } else if (psource->pixels == PIXELS_DEFAULT_BACKGROUND) {
                memcpy(pdest, DefaultBackgroundPointer + xpos - ScreenLeftBorderX, ScreenRightBorderX - xpos + 1);
                return;
            } else if (psource->pixels == PIXELS_DEFAULT_FOREGROUND) {
                memcpy(pdest, DefaultForegroundPointer + xpos - ScreenLeftBorderX, ScreenRightBorderX - xpos + 1);
                return;
            }
        }
        // Middle efficient_canvas_segment: left and right aligned
        if (PIXELS_IS_POINTER(psource->pixels)) {
            memcpy(pdest, PIXELS_TO_POINTER(psource->pixels), psource->xsize);
        } else if (psource->pixels == PIXELS_DEFAULT_BACKGROUND) {
            memcpy(pdest, DefaultBackgroundPointer + xpos - ScreenLeftBorderX, psource->xsize);
        } else if (psource->pixels == PIXELS_DEFAULT_FOREGROUND) {
            memcpy(pdest, DefaultForegroundPointer + xpos - ScreenLeftBorderX, psource->xsize);
        }
        xpos += psource->xsize;
        pdest += psource->xsize;
        psource = psource + 1;
    }
}

// Identical to render_row1, except using 2 variables
// See render_row1
void canvas::render_row2(unsigned char* pdest, int y) {
    efficient_canvas_segment* psource = row_positions2[y];
    int xpos = row_x_positions2[y];
    while (xpos > ScreenLeftBorderX) {
        psource -= 1;
        xpos -= psource->xsize;
    }
    while (xpos + psource->xsize <= ScreenLeftBorderX) {
        xpos = xpos + psource->xsize;
        psource += 1;
    }
    row_positions2[y] = psource;
    row_x_positions2[y] = xpos;

    int offset = ScreenLeftBorderX - xpos;
    if (xpos + psource->xsize > ScreenRightBorderX) {
        int length = ScreenRightBorderX - xpos + 1;
        if (PIXELS_IS_POINTER(psource->pixels)) {
            memcpy(pdest, PIXELS_TO_POINTER(psource->pixels) + ScreenLeftBorderX - xpos, length - offset);
        } else if (psource->pixels == PIXELS_DEFAULT_BACKGROUND) {
            memcpy(pdest, DefaultBackgroundPointer, length - offset);
        } else if (psource->pixels == PIXELS_DEFAULT_FOREGROUND) {
            memcpy(pdest, DefaultForegroundPointer, length - offset);
        }
        return;
    }

    // First efficient_canvas_segment: might not be left-aligned
    int length = psource->xsize - offset;
    if (PIXELS_IS_POINTER(psource->pixels)) {
        memcpy(pdest, PIXELS_TO_POINTER(psource->pixels) + ScreenLeftBorderX - xpos, length);
    } else if (psource->pixels == PIXELS_DEFAULT_BACKGROUND) {
        memcpy(pdest, DefaultBackgroundPointer, length);
    } else if (psource->pixels == PIXELS_DEFAULT_FOREGROUND) {
        memcpy(pdest, DefaultForegroundPointer, length);
    }
    xpos += psource->xsize;
    psource += 1;
    pdest += length;

    // Remaining efficient_canvas_segments:
    while (xpos <= ScreenRightBorderX) {
        if (xpos + psource->xsize > ScreenRightBorderX) {
            // Last efficient_canvas_segment: might not be right-aligned
            if (PIXELS_IS_POINTER(psource->pixels)) {
                memcpy(pdest, PIXELS_TO_POINTER(psource->pixels), ScreenRightBorderX - xpos + 1);
                return;
            } else if (psource->pixels == PIXELS_DEFAULT_BACKGROUND) {
                memcpy(pdest, DefaultBackgroundPointer + xpos - ScreenLeftBorderX, ScreenRightBorderX - xpos + 1);
                return;
            } else if (psource->pixels == PIXELS_DEFAULT_FOREGROUND) {
                memcpy(pdest, DefaultForegroundPointer + xpos - ScreenLeftBorderX, ScreenRightBorderX - xpos + 1);
                return;
            }
        }
        // Middle efficient_canvas_segment: left and right aligned
        if (PIXELS_IS_POINTER(psource->pixels)) {
            memcpy(pdest, PIXELS_TO_POINTER(psource->pixels), psource->xsize);
        } else if (psource->pixels == PIXELS_DEFAULT_BACKGROUND) {
            memcpy(pdest, DefaultBackgroundPointer + xpos - ScreenLeftBorderX, psource->xsize);
        } else if (psource->pixels == PIXELS_DEFAULT_FOREGROUND) {
            memcpy(pdest, DefaultForegroundPointer + xpos - ScreenLeftBorderX, psource->xsize);
        }
        xpos += psource->xsize;
        pdest += psource->xsize;
        psource = psource + 1;
    }
}

// Convert from elmameters to pixels using the canvas' zoom
void canvas::convert_meters_to_pixels(vect2 meters, int* px, int* py) {
    vect2 dr = meters - origin;
    if (is_minimap) {
        // Minimap
        *px = (int)(MetersToPixels / MinimapScaleFactor * dr.x);
        *py = (int)(MetersToPixels / MinimapScaleFactor * dr.y);
    } else {
        // Not minimap
        *px = (int)(MetersToPixels * dr.x);
        *py = (int)(MetersToPixels * dr.y);
    }
    return;
}

// Render the canvas
void canvas::render(bool player1, pic8* ppic, vect2 corner, int x1, int y1, int x2, int y2) {
    if (x1 >= x2 || y1 >= y2) {
        internal_error("canvas::render x1 >= x2 || y1 >= y2!");
    }
    // Convert the frame of reference from elmameters to pixels
    int screen_top_border_y = 0;
    convert_meters_to_pixels(corner, &ScreenLeftBorderX, &screen_top_border_y);
    int screen_bottom_border_y = screen_top_border_y - y1 + y2; // TODO +1 in canvas:render_minimap but not here
    ScreenRightBorderX = ScreenLeftBorderX - x1 + x2;           // TODO +1 in canvas:render_minimap but not here
    if (ScreenLeftBorderX < 20 || ScreenRightBorderX > pixel_width - 20 || screen_top_border_y < 20 ||
        screen_bottom_border_y > pixel_height - 20) {
        internal_error("canvas::render ScreenLeftBorderX < 20 || ScreenRightBorderX > pixel_width-20 || "
                       "screen_top_border_y < 20 || "
                       "screen_bottom_border_y > pixel_height-20!");
    }

    // Calculate the default ground/sky texture x-offset for the left edge of the screen
    int foreground_ysize = Plgr->pforeground->getysize();
    int background_ysize = Plgr->pbackground->getysize();
    int foreground_x = ScreenLeftBorderX % Plgr->foreground_original_width;
    int background_x = (ScreenLeftBorderX / 2) % Plgr->background_original_width;

    // Draw each row
    int y = screen_top_border_y - y1;
    if (player1) {
        for (int i = y1; i <= y2; i++) {
            // Store a reference to the default texture at the left edge of the screen
            DefaultForegroundPointer = &Plgr->pforeground->rows[(y + i) % foreground_ysize][foreground_x];
            DefaultBackgroundPointer = &Plgr->pbackground->rows[(i - y1) % background_ysize][background_x];
            render_row1(&ppic->rows[i][x1], y + i);
        }
    } else {
        for (int i = y1; i <= y2; i++) {
            // Store a reference to the default texture at the left edge of the screen
            DefaultForegroundPointer = &Plgr->pforeground->rows[(y + i) % foreground_ysize][foreground_x];
            DefaultBackgroundPointer = &Plgr->pbackground->rows[(i - y1) % background_ysize][background_x];
            render_row2(&ppic->rows[i][x1], y + i);
        }
    }
}

// Render the minimap
void canvas::render_minimap(bool player1, pic8* ppic, vect2 corner, int x1, int y1, int x2, int y2) {
    // Default ground/sky is just a solid color, no need to do calculations
    DefaultForegroundPointer = Plgr->minimap_foreground_palette_id;
    DefaultBackgroundPointer = Plgr->minimap_background_palette_id;
    if (x1 >= x2 || y1 >= y2) {
        internal_error("canvas::render x1 >= x2 || y1 >= y2!");
    }
    // Convert the frame of reference from elmameters to pixels
    int screen_top_border_y = 0;
    convert_meters_to_pixels(corner, &ScreenLeftBorderX, &screen_top_border_y);
    int screen_bottom_border_y = screen_top_border_y - y1 + y2 + 1; // TODO +1 here but not in canvas::render
    ScreenRightBorderX = ScreenLeftBorderX - x1 + x2 + 1;           // TODO +1 here but not in canvas::render
    if (ScreenLeftBorderX < 20 || ScreenRightBorderX > pixel_width - 20 || screen_top_border_y < 20 ||
        screen_bottom_border_y > pixel_height - 20) {
        internal_error("canvas::render ScreenLeftBorderX < 20 || ScreenRightBorderX > pixel_width-20 || "
                       "screen_top_border_y < 20 || "
                       "screen_bottom_border_y > pixel_height-20!");
    }

    // Draw each row
    int y = screen_top_border_y - y1;
    if (player1) {
        for (int i = y1; i <= y2; i++) {
            render_row1(&ppic->rows[i][x1], y + i);
        }
    } else {
        for (int i = y1; i <= y2; i++) {
            render_row2(&ppic->rows[i][x1], y + i);
        }
    }
}

// Returns 1 if the pixel above (x, y) is a non-grass texture/sprites with a distance of 500 or less
// Rendering bug: It should actually check if the distance is less than 500 to prevent floating foreground grass
static bool above_is_grass(int x, int y, linked_segment_searcher* psearcher) {
    if (!ReferenceQgrassSegment) {
        internal_error("above_is_grass !ReferenceQgrassSegment");
    }
    linked_canvas_segment* plinked_segment = psearcher->get_linked_segment(x, y + 1);
    if (PIXELS_IS_ENUM(plinked_segment->pixels)) {
        return false;
    }
    if (plinked_segment->pixels == ReferenceQgrassSegment->pixels) {
        return false;
    }
    return plinked_segment->distance <= 500;
}

// Count the number of consecutive pixels located at (x1, y + 1) up to (x2, y + 1)
// that are not non-grass texture/sprites with distance of 500 or less
static int count_consecutive_above_not_grass(int x1, int x2, int y, linked_segment_searcher* psearcher) {
    int count = 0;
    while (x1 < x2) {
        if (above_is_grass(x1, y, psearcher)) {
            return count;
        }
        count += 1;
        x1 += 1;
    }
    return count;
}

// Count the number of consecutive pixels located at (x1, y + 1) up to (x2, y + 1)
// that are non-grass texture/sprites with distance of 500 or less
static int count_consecutive_above_grass(int x1, int x2, int y, linked_segment_searcher* psearcher) {
    int count = 0;
    while (x1 < x2) {
        if (!above_is_grass(x1, y, psearcher)) {
            return count;
        }
        count += 1;
        x1 += 1;
    }
    return count;
}

// Find textures or sprites that are foreground located directly above grass
// Convert the top pixel row of QGRASS to foreground if it is touching said foreground texture/sprite
void canvas::create_foreground_grass() {
    // Use psearcher for more efficient searching
    linked_segment_searcher searcher(this);
    bool alternate_distance = false;
    for (int i = 10; i < pixel_height - 10; i++) {
        linked_canvas_segment* plinked_segment = linked_rows[i];
        int j = row_x_positions1[i];
        if (j > 10) {
            internal_error("create_foreground_grass j > 10");
        }
        // Check all the linked_canvas_segments
        while (plinked_segment) {
            int xsize = plinked_segment->xsize;
            linked_canvas_segment* pnext = plinked_segment->pnext;
            ReferenceQgrassSegment = plinked_segment;
            // Check linked_canvas_segments that are background and QGRASS
            if (PIXELS_IS_TEXTURE(plinked_segment->pixels) &&
                Plgr->textures[PIXELS_TO_TEXTURE(plinked_segment->pixels)].is_qgrass &&
                plinked_segment->distance > 500) {
                // Check to see if any part of the linked_canvas_segment should be converted to foreground
                int x1 = j;
                int x2 = j + plinked_segment->xsize;
                while (x1 < x2) {
                    // Not foreground
                    int skip = count_consecutive_above_not_grass(x1, x2, i, &searcher);
                    x1 += skip;
                    // Foreground!
                    int count = count_consecutive_above_grass(x1, x2, i, &searcher);
                    if (count > 0) {
                        // Convert to foreground
                        alternate_distance = !alternate_distance;
                        if (alternate_distance) {
                            draw_pixels(plinked_segment->pixels, 223, x1, x1 + count - 1, i, CANVAS_CLIPPING_UNCLIPPED);
                        } else {
                            draw_pixels(plinked_segment->pixels, 224, x1, x1 + count - 1, i, CANVAS_CLIPPING_UNCLIPPED);
                        }
                    }
                    x1 += count;
                }
            }
            j += xsize;
            plinked_segment = pnext;
        }
    }
}

// Create all 3 canvases: background, foreground, minimap
void create_canvases() {
    // Load the default ground/sky textures
    Plgr->reload_default_textures();

    // Reset all the canvases
    delete Pcanvas_background;
    Pcanvas_background = nullptr;
    delete Pcanvas_foreground;
    Pcanvas_foreground = nullptr;
    delete Pcanvas_minimap;
    Pcanvas_minimap = nullptr;

    // Create the background canvas
    Pcanvas_background = new canvas(false);
    if (!Pcanvas_background) {
        internal_error("create_canvases memory!");
    }
    // Add foreground grass
    Pcanvas_background->create_foreground_grass();

    // Create the foreground canvas
    Pcanvas_foreground = new canvas(Pcanvas_background);
    if (!Pcanvas_foreground) {
        internal_error("create_canvases memory!");
    }
    // Copy only foreground pixels to the canvas
    for (int i = 0; i < Pcanvas_background->pixel_height; i++) {
        linked_canvas_segment* plinked_segment = Pcanvas_background->linked_rows[i];
        int xpos = Pcanvas_background->row_x_positions1[i];
        if (xpos > 100) {
            internal_error("create_canvases xpos > 100!");
        }
        while (plinked_segment) {
            // We found some foreground pixels
            if (plinked_segment->distance < 500 && !PIXELS_IS_ENUM(plinked_segment->pixels)) {
                Pcanvas_foreground->draw_pixels(plinked_segment->pixels, plinked_segment->distance, xpos,
                                                xpos + plinked_segment->xsize - 1, i, CANVAS_CLIPPING_EMPTY);
                // Delete the background canvas' pixels since it will be overwritten by foreground
                plinked_segment->pixels = PIXELS_TRANSPARENT;
            }
            xpos += plinked_segment->xsize;
            plinked_segment = plinked_segment->pnext;
        }
    }

    // Efficiency functions to make the canvas faster to render
    Pcanvas_background->convert_default_ground_to_pointers();
    Pcanvas_background->merge_superfluous_adjacent_segments();
    Pcanvas_background->convert_textures_to_pointers();
    Pcanvas_background->convert_linked_segments_to_efficient_segments();
    Pcanvas_background->delete_linked_segments();

    Pcanvas_foreground->merge_superfluous_adjacent_segments();
    Pcanvas_foreground->convert_textures_to_pointers();
    Pcanvas_foreground->convert_linked_segments_to_efficient_segments();
    Pcanvas_foreground->delete_linked_segments();

    // Create the minimap canvas
    Pcanvas_minimap = new canvas(true);
    if (!Pcanvas_minimap) {
        internal_error("create_canvases memory!");
    }
    Pcanvas_minimap->convert_linked_segments_to_efficient_segments();
    Pcanvas_minimap->delete_linked_segments();

    // Calculate the rendering position of objects
    Pcanvas_background->calculate_object_positions();
    Pcanvas_minimap->calculate_object_positions();
}

// A helper class to rapidly locate linked_canvas_segments
linked_segment_searcher::linked_segment_searcher(canvas* pcanvas_p) {
    current_x = -1;
    current_y = -1;
    pcurrent_linked_segment = nullptr;
    pcanvas = pcanvas_p;
}

// Grab a pmd more efficiently
linked_canvas_segment* linked_segment_searcher::get_linked_segment(int x, int y) {
    // If we are searching to the right of the previous linked_canvas_segment search result, use this shortcut
    if (y == current_y && x >= current_x) {
        while (x >= current_x + pcurrent_linked_segment->xsize) {
            current_x += pcurrent_linked_segment->xsize;
            pcurrent_linked_segment = pcurrent_linked_segment->pnext;
        }
        return pcurrent_linked_segment;
    } else {
        // Otherwise fallback to just traversing the list normally
        if (y < 0 || y >= pcanvas->pixel_height) {
            internal_error("linked_segment_searcher y < 0 || y >= pcanvas->pixel_height");
        }
        current_y = y;
        pcurrent_linked_segment = pcanvas->linked_rows[y];
        current_x = pcanvas->row_x_positions1[y];
        if (current_x > 10) {
            internal_error("linked_segment_searcher current_x > 10");
        }

        while (x >= current_x + pcurrent_linked_segment->xsize) {
            current_x += pcurrent_linked_segment->xsize;
            pcurrent_linked_segment = pcurrent_linked_segment->pnext;
        }
        return pcurrent_linked_segment;
    }
}