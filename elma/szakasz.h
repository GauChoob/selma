#pragma once

#include "vekt2.h"

class topol;

/**
 * Represents a single line in the level
 */
struct line {
    vect2 r;           // Coordinate of point 1
    vect2 v;           // Vector from point 1 to point 2
    vect2 unit_vector; // Unit vector of v
    double length;     // Length of v
};

/**
 * Linked list of lines
 * Used to have a collection of lines that all cross near a certain x, y
 * position in the map
 */
struct line_node {
    line* pline;      // Current element
    line_node* pnext; // Next element of the linked list
};

typedef line_node* pline_node;

#define LINE_NODE_BLOCK_SIZE 500
/* Linked list of allocated memory for line_node. */
struct line_node_array {
    line_node nodes[LINE_NODE_BLOCK_SIZE]; // Memory allocated for line_node
    line_node_array* pnext_array;          // Pointer to next struct with more memory
};

/* This class contains a list of all the lines in a level (linelist). It also
 * contains a linked list of lines for every 1.0x1.0 square of the map to use
 * for collision detection. */
class lines {
    line* linelist;                // An array of lines of length allocated_linelist_length
    int allocated_linelist_length; // Memory has been allocated for this many lines
    int linelist_length;           // Actual total number of lines in level
    int linelist_current_index;    // When iterating through the lines, the current line index

    pline_node* collision_grid;          // List of all lines near each x/y pos (i=collision_grid_width*y+x)
    int collision_grid_width;            // Width of collision_grid
    int collision_grid_height;           // Height of collision_grid
    double collision_grid_cell_size;     // Size of spatial partition for collision_grid. 1.0 in Elma
    vect2 origin;                        // Bottom-left map corner
    line_node* collision_grid_next_node; // Iterator of lines for one cell from collision_grid
    void add_line_to_collision_grid(line* pline, double max_radius);
    void add_line_to_cell(int grid_x, int grid_y, line* pline);

    line_node_array* pline_node_array; // Linked list allocated memory for line_node
    int line_node_array_index;         // Index of next free line_node in pline_node_array
    line_node* get_new_line_node();
    void delete_all_line_nodes();

  public:
    lines(topol* ptop);
    ~lines();

    void setup(double max_radius);
    void select_collision_grid_cell(vect2 r);
    line* get_next_line_from_collision_grid_cell();

    void iterate_all_lines();
    line* get_next_line();
};

extern lines* Plines;