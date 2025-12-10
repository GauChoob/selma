#include "szakasz.h"
#include "gyuru.h"
#include "topol.h"
#include "w_v.h"
#include "all.h"

// Lines class

static const int MaxLines = TOPOL_MAX_VERTICES + 130;
lines* Plines;

// Initialize a lines object
lines::lines(topol* ptop) {
    // Initialize
    linelist = nullptr;
    allocated_linelist_length = linelist_length = 0;
    collision_grid = nullptr;
    collision_grid_width = 1;
    collision_grid_height = 1;
    collision_grid_cell_size = 1.0;
    origin = vect2(0, 0);
    collision_grid_next_node = nullptr;
    pline_node_array = nullptr;
    line_node_array_index = 0;

    // Allocate memory
    linelist = new line[MaxLines];
    if (!linelist) {
        external_error("memory lines::lines!");
        return;
    }
    allocated_linelist_length = MaxLines;
    for (int i = 0; i < allocated_linelist_length; i++) {
        memset(&linelist[i], 0, sizeof(line));
    }

    // Load all the polygons
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        polygon* ppoly = ptop->polygons[i];
        if (!ppoly) {
            continue;
        }
        // Skip grass
        if (ppoly->is_grass) {
            continue;
        }
        for (int j = 0; j < ppoly->vertex_count; j++) {
            if (linelist_length >= MaxLines) {
                internal_error("lines::lines linelist_length >= MaxLines!");
            }

            vect2 r1, r2;
            if (j < ppoly->vertex_count - 1) {
                r1 = ppoly->vertices[j];
                r2 = ppoly->vertices[j + 1];
            } else {
                r1 = ppoly->vertices[j];
                r2 = ppoly->vertices[0];
            }
            linelist[linelist_length].r = r1;
            linelist[linelist_length].v = r2 - r1;

            // Invert y
            linelist[linelist_length].r.y = -linelist[linelist_length].r.y;
            linelist[linelist_length].v.y = -linelist[linelist_length].v.y;

            linelist_length++;
        }
    }
}

lines::~lines() {
    if (linelist) {
        delete[] linelist;
    }
    if (collision_grid) {
        delete collision_grid;
    }
    delete_all_line_nodes();
}

// Get a new unused line_node from the memory struct line_node_array, which is an array of line_node
line_node* lines::get_new_line_node() {
    // No nodes exist, initialize first node
    if (!pline_node_array) {
        pline_node_array = new line_node_array;
        if (!pline_node_array) {
            external_error("memory!");
        }
        pline_node_array->pnext_array = nullptr;
        line_node_array_index = 0;
    }
    // Grab the last memory structure
    line_node_array* pnode_array = pline_node_array;
    while (pnode_array->pnext_array) {
        pnode_array = pnode_array->pnext_array;
    }
    // If we've hit the end of the array in the last memory structure, create a new structure element
    if (line_node_array_index == LINE_NODE_BLOCK_SIZE) {
        pnode_array->pnext_array = new line_node_array;
        pnode_array = pnode_array->pnext_array;
        if (!pnode_array) {
            external_error("memory!");
        }
        pnode_array->pnext_array = nullptr;
        line_node_array_index = 0;
    }
    // Return the new line_node
    line_node_array_index++;
    return &pnode_array->nodes[line_node_array_index - 1];
}

void lines::delete_all_line_nodes() {
    line_node_array* pnode_array = pline_node_array;
    pline_node_array = nullptr;
    while (pnode_array) {
        line_node_array* previous_node_array = pnode_array;
        pnode_array = pnode_array->pnext_array;
        delete previous_node_array;
    }
}

/* collision_grid is a list representing a grid of the map, where each element represents a zone of dimensions 1.0x1.0
   Each element of collision_grid contains a linked list of all the lines that cross into this zone

   We create a new line_node and attach it to collision_grid[grid_y*dimx + grid_x]*/
void lines::add_line_to_cell(int grid_x, int grid_y, line* pline) {
    // Check out of bounds
#ifdef TEST
    if (grid_x < 0 || grid_y < 0) {
        internal_error("grid_x < 0 || grid_y < 0!");
    }
#endif
    if (grid_x >= collision_grid_width || grid_y >= collision_grid_height) {
        return;
    }
    // Create a new line_node for the linked list
    line_node* pnew_node = get_new_line_node();
    pnew_node->pnext = nullptr;
    pnew_node->pline = pline;
    line_node* pold_node = collision_grid[collision_grid_width * grid_y + grid_x];
    // Add the line_node to the linked list
    if (!pold_node) {
        collision_grid[collision_grid_width * grid_y + grid_x] = pnew_node;
        return;
    }
    while (pold_node->pnext) {
        pold_node = pold_node->pnext;
    }
    pold_node->pnext = pnew_node;
}

// Add one line to the collision lookup table
void lines::add_line_to_collision_grid(line* pline, double max_radius) {
    // Get the length of the line and the unit vector
    pline->length = abs(pline->v);
    if (pline->length < 0.00000001) {
        internal_error("pline->length < 0.00000001!");
    }
    pline->unit_vector = get_unit_vector(pline->v);

    // Convert to collision_grid units.
    vect2 v = pline->v;
    vect2 r = pline->r - origin;

    v = v * (1 / collision_grid_cell_size);
    r = r * (1 / collision_grid_cell_size);

    // max_radius represents the radius of the wheel as it is the largest. Extend by 50% just to be safe
    max_radius *= 1.5 / collision_grid_cell_size;

    // The line is taller than long. Let's invert x and y temporarily so the line is always longer than tall
    bool invert_axis = false;
    if (fabs(v.y) > fabs(v.x)) {
        invert_axis = true;
        double tmpd = v.x;
        v.x = v.y;
        v.y = tmpd;
        tmpd = r.x;
        r.x = r.y;
        r.y = tmpd;
    }
    // Invert the line so it is always left to right
    if (v.x < 0) {
        r = r + v;
        v = Vect2null - v;
    }
    // Get the line equation, plotting from r.x - max_radius to r.x + v.x + max_radius
    double m = v.y / v.x;
    double y0 = r.y - m * r.x;
    double xstart = r.x - max_radius;
    int grid_x = 0;
    if (xstart > 0) {
        // Cap the starting x to be at least 0
        grid_x = (int)(xstart);
    }
    if (r.x + v.x + max_radius < 0) {
        internal_error("lines::add_line_to_collision_grid r.x+v.x+max_radius < 0!");
    }
    int xend = (int)(r.x + v.x + max_radius);
    // For every collision_grid cell
    while (grid_x <= xend) {
        // Get the minimum and maximum y in the cell
        double y1 = m * grid_x + y0;
        double y2 = m * (grid_x + 1) + y0;
        if (y1 > y2) {
            double tmpd = y1;
            y1 = y2;
            y2 = tmpd;
        }
        // Extend by the wheel radius up and down
        y1 -= max_radius;
        y2 += max_radius;
#ifdef TEST
        if (y1 > y2) {
            internal_error("lines::add_line_to_collision_grid y1 > y2!");
        }
#endif
        if (y2 < 0.0) {
            internal_error("lines::add_line_to_collision_grid y2 < 0.0!");
        }
        // Make sure we aren't out of bounds
        int grid_y = 0;
        if (y1 > 0) {
            grid_y = (int)(y1);
        }
        int yend = (int)(y2);
        while (grid_y <= yend) {
            // Add the line to all the cells that are crossed at this x position
            if (invert_axis) {
                // Uninvert x and y if necessary
                add_line_to_cell(grid_y, grid_x, pline);
            } else {
                add_line_to_cell(grid_x, grid_y, pline);
            }

            grid_y++;
        }
        grid_x++;
    }
}

// Set-up
// 1) Get origin and dimensions
// 2) Initialize collision_grid, the collision lookup
void lines::setup(double max_radius) {
    if (linelist_length <= 0) {
        internal_error("lines::setup linelist_length <= 0!");
    }
    if (collision_grid) {
        internal_error("lines::setup collision_grid != nullptr!");
    }

    collision_grid_cell_size = 1.0;

    // Get min/max values
    iterate_all_lines();
    line* pline = get_next_line();
    if (!pline) {
        internal_error("No lines defined!");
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

        // TODO: we technically don't need to check all the endpoints because in Elma all polygons are closed loops, but
        // oh well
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
        pline = get_next_line();
    }
    // Add a small margin for safety
    minx -= 6.0;
    miny -= 6.0;
    maxx += 6.0;
    maxy += 6.0;
    origin = vect2(minx, miny);
    double xsized = (maxx) - (minx);
    double ysized = (maxy) - (miny);

    // Get the x/y dimensions in collision_grid units
    collision_grid_width = (int)(xsized / collision_grid_cell_size + 1);
    collision_grid_height = (int)(ysized / collision_grid_cell_size + 1);
    if (collision_grid_width < 0 || collision_grid_height < 0) {
        internal_error("collision_grid_width < 0 || collision_grid_height < 0!");
    }
    // TODO map size is limited here
    if (collision_grid_width > 200 || collision_grid_height > 200) {
        internal_error("collision_grid_width > 200 || collision_grid_height > 200!");
    }

    // Initialize collision_grid the collision table
    unsigned int grid_size = collision_grid_width * collision_grid_height;
    collision_grid = new pline_node[grid_size];
    if (!collision_grid) {
        external_error("memory!");
    }
    for (unsigned int i = 0; i < grid_size; i++) {
        collision_grid[i] = nullptr;
    }

    // Populate the collision table
    iterate_all_lines();
    pline = get_next_line();
    while (pline) {
        add_line_to_collision_grid(pline, max_radius);
        pline = get_next_line();
    }
}

// Load the collision cell from collision_grid corresponding to position r
void lines::select_collision_grid_cell(vect2 r) {
    if (!collision_grid) {
        internal_error("lines::select_collision_grid_cell !collision_grid!");
    }
    r = (r - origin) * (1 / collision_grid_cell_size);
    int grid_x = 0;
    if (r.x > 0) {
        grid_x = (int)(r.x);
    }
    int grid_y = 0;
    if (r.y > 0) {
        grid_y = (int)(r.y);
    }

    if (grid_x > collision_grid_width) {
        internal_error("lines::select_collision_grid_cell grid_x > collision_grid_width!");
    }
    if (grid_x == collision_grid_width) {
        grid_x = collision_grid_width - 1;
    }
    if (grid_y > collision_grid_height) {
        internal_error("lines::select_collision_grid_cell grid_y > collision_grid_height!");
    }
    if (grid_y == collision_grid_height) {
        grid_y = collision_grid_height - 1;
    }
    collision_grid_next_node = collision_grid[collision_grid_width * grid_y + grid_x];
}

// Get the next line of potential collision from the collision cell in collision_grid
line* lines::get_next_line_from_collision_grid_cell() {
    if (!collision_grid_next_node) {
        return nullptr;
    }
#ifdef TEST
    if (!collision_grid_next_node->pline) {
        internal_error("lines::get_next_line_from_collision_grid_cell !collision_grid_next_node->pline");
    }
#endif
    line* pret = collision_grid_next_node->pline;
    collision_grid_next_node = collision_grid_next_node->pnext;
    return pret;
}

// Reset to iterate through all lines in the level
void lines::iterate_all_lines() { linelist_current_index = 0; }

// Grab the next line in the level
line* lines::get_next_line() {
    if (linelist_current_index >= linelist_length) {
        return nullptr;
    }
    linelist_current_index++;
    return &linelist[linelist_current_index - 1];
}