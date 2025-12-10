#pragma once

#include "vekt2.h"

class sprite;
class pic8;
class grass;

class linked_segment_searcher;
struct line;

#define CANVAS_MAX_HEIGHT 12000

/* An alternative enum for clipping used in some functions. Not the same order
 * as .lev/.lgr files. */
enum CanvasClipping {
    CANVAS_CLIPPING_GROUND = 0,
    CANVAS_CLIPPING_SKY = 1,
    CANVAS_CLIPPING_UNCLIPPED = 2,
    CANVAS_CLIPPING_EMPTY = 3,
};

/* This type specifies the pixel data for a horizontal string of pixels within
 * a linked_canvas_segment or efficient_canvas_segment. It is casted to either an enum, int or pointer
 * depending on its value.
 */
typedef unsigned char* pixels_reference;
#define PIXELS_ENUM_START 0
#define PIXELS_DEFAULT_BACKGROUND ((pixels_reference)(0)) // Sky
#define PIXELS_DEFAULT_FOREGROUND ((pixels_reference)(1)) // Ground
#define PIXELS_TRANSPARENT ((pixels_reference)(2))        // Transparent
#define PIXELS_ENUM_END 10
#define PIXELS_TEXTURE_START 10
#define PIXELS_TEXTURE_0 (PIXELS_TEXTURE_START + 0)
#define PIXELS_TEXTURE_99 (PIXELS_TEXTURE_START + 99)
#define PIXELS_TEXTURE_END (PIXELS_TEXTURE_START + 100)
#define PIXELS_POINTER_START 0x800
#define PIXELS_POINTER_START_STRING "2048"
#define PIXELS_TO_POINTER(VAR) ((unsigned char*)(VAR))
#define PIXELS_TO_TEXTURE(VAR) ((int)((VAR) - PIXELS_TEXTURE_START))
#define POINTER_TO_PIXELS(VAR) ((pixels_reference)(VAR))
#define TEXTURE_TO_PIXELS(VAR) ((pixels_reference)(VAR + PIXELS_TEXTURE_START))
#define PIXELS_IS_POINTER(VAR) (((int)(VAR) & 0xfffff800) != 0)
#define PIXELS_IS_ENUM(VAR) ((int)(VAR) < PIXELS_TEXTURE_START)
#define PIXELS_IS_TEXTURE(VAR) (!PIXELS_IS_POINTER(VAR) && !PIXELS_IS_ENUM(VAR))

/* Defines a horizontal segment of pixels that all share the same source of
 * pixel data. These are chained together horizontally to make one row of the
 * rendered level */
struct linked_canvas_segment {
    linked_canvas_segment* pnext; // Next element to the right of this one
    union {
        int xpos;  // In pixels from the left edge, changed to length
        int xsize; // Width of the data, changed from XPos
    };
    int distance;            // Distance, Usually 0-999. Sky is temporarily 10000-10999
    pixels_reference pixels; // Image data
};

/* A smaller and more efficient version of linked_canvas_segment that uses a sequential list
 * instead of a linked list */
struct efficient_canvas_segment {
    int xsize;               // Width of the data, should be no more than 640
    pixels_reference pixels; // Image data
};

#define LINKED_CANVAS_SEGMENT_BLOCK_SIZE 10000

/* Linked list allocated memory for linked_canvas_segment. Deleted after canvas is initialized
 */
struct linked_canvas_segment_array {
    linked_canvas_segment nodes[LINKED_CANVAS_SEGMENT_BLOCK_SIZE]; // Memory allocated for linked_canvas_segment
    linked_canvas_segment_array* pnext_array; // Pointer to next linked_canvas_segment_array with more memory
};

/* Canvas for the game.
 */
class canvas {
  public:
    linked_canvas_segment_array* plinked_segment_array; // Linked list of allocated memory for linked_canvas_segment
    linked_canvas_segment_array* platest_linked_segment_array;   // Last struct from plinked_segment_array
    int linked_segment_array_index;                              // Next unused linked_canvas_segment index, 0-10000
    efficient_canvas_segment* segment_array;                     // Entire level canvas in an array
    bool is_minimap;                                             // true if minimap, false if main level
    vect2 origin;                                                // Bottom-left corner in elmameters
    double width;                                                // Width in elmameters
    double height;                                               // Height in elmameters
    int pixel_width;                                             // Width in pixels
    int pixel_height;                                            // Height in pixels
    linked_canvas_segment* linked_rows[CANVAS_MAX_HEIGHT];       // Entire level (deleted during init)
    efficient_canvas_segment* rows[CANVAS_MAX_HEIGHT];           // Pointer to start of each row in canvas
    int row_x_positions1[CANVAS_MAX_HEIGHT];                     // Position of shifted CanvasRows
    efficient_canvas_segment* row_positions1[CANVAS_MAX_HEIGHT]; // CanvasRows shifted left/right
    int row_x_positions2[CANVAS_MAX_HEIGHT];                     // Position of shifted CanvasRows
    efficient_canvas_segment* row_positions2[CANVAS_MAX_HEIGHT]; // CanvasRows shifted left/right

    // Helper
    linked_canvas_segment* get_new_linked_segment();
    void set_origin_and_size();
    void draw_line(line* psz);

    // Process data
    void convert_default_ground_to_pointers();
    void merge_superfluous_adjacent_segments();
    void convert_textures_to_pointers();
    void convert_linked_segments_to_efficient_segments();
    void calculate_object_positions();

    // Draw sprites
    linked_canvas_segment* draw_one_segment(linked_canvas_segment* pdest, pixels_reference source, int dest_x_left,
                                            int source_x_left, int source_x_right, int source_distance,
                                            linked_canvas_segment* pdest_prev, bool* pmergeable_with_prev,
                                            CanvasClipping clipping);
    void draw_pixels(pixels_reference source, int source_distance, int x_left, int x_right, int y,
                     CanvasClipping clipping);
    void draw_texture(sprite* psp, int texture_index, int mask_index, CanvasClipping clipping);
    void draw_sprites(CanvasClipping clipping);

    // Draw grass
    void draw_qgrass_texture(grass* pgrass, int qupdown_index, int x, int y, CanvasClipping clipping);
    void draw_qupdown(grass* pgrass, int qupdown_index, int x, int y, CanvasClipping clipping);
    void draw_grass_polygon(grass* pgrass, int* pheightmap, int heightmap_length, int x0, CanvasClipping clipping);
    void draw_grass_polygons(CanvasClipping clipping);

    // Main
    void draw_killers();
    void adjust_sky_distance();

    canvas(bool minimap);
    canvas(canvas* pold_canvas);
    ~canvas();
    void delete_linked_segments();

    // Render
    void render_row1(unsigned char* pdest, int y);
    void render_row2(unsigned char* pdest, int y);
    void convert_meters_to_pixels(vect2 meters, int* px, int* py);
    void render(bool player1, pic8* ppic, vect2 corner, int x1, int y1, int x2, int y2);
    void render_minimap(bool player1, pic8* ppic, vect2 corner, int x1, int y1, int x2, int y2);

    // Foreground grass
    void create_foreground_grass();
};

/* A class meant to keep track of our current position for efficient linked_canvas_segment lookup */
class linked_segment_searcher {
  public:
    canvas* pcanvas;                                // Canvas
    int current_x;                                  // Current x position
    int current_y;                                  // Current y position
    linked_canvas_segment* pcurrent_linked_segment; // Currently selected linked_canvas_segment

    linked_segment_searcher(canvas* pcanvas_p);
    linked_canvas_segment* get_linked_segment(int x, int y);
};

int count_consecutive_transparent_pixels(int x, int width, unsigned char* prow, unsigned char transparency);
int count_consecutive_solid_pixels(int x, int width, unsigned char* prow, unsigned char transparency);
void create_canvases();

extern canvas* Pcanvas_background;
extern canvas* Pcanvas_foreground;
extern canvas* Pcanvas_minimap;