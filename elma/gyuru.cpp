#include "gyuru.h"
#include "dialog.h"
#include "display.h"
#include "kozos.h"
#include "topol.h"
#include "w_v.h"
#include "all.h"

// Polygon

// Create a default polygon (New level polygon)
polygon::polygon() {
    vertex_count = 0;
    allocated_vertices = 10;
    is_grass = 0;
    vertices = new vect2[allocated_vertices];
    for (int i = 0; i < allocated_vertices; i++) {
        vertices[i].x = 0;
        vertices[i].y = 0;
    }
    vertices[0].x = -24;
    vertices[0].y = -8;
    vertices[1].x = 24;
    vertices[1].y = -8;
    vertices[2].x = 24;
    vertices[2].y = 2;
    vertices[3].x = -24;
    vertices[3].y = 2;
    vertex_count = 4;
}

polygon::~polygon() {
    if (vertices) {
        delete vertices;
    }
    vertices = nullptr;
}

// Update the position of one vertex
void polygon::update_vertex_position(int v, double x, double y) {
    if (v < 0 || v >= vertex_count) {
        internal_error("polygon::update_vertex_position v < 0 || v >= vertex_count!");
    }
    vertices[v].x = x;
    vertices[v].y = y;
}

// Draw one line of the polygon
void polygon::render_one_line(int v, bool forward, bool dotted) {
    if (v < 0 || v >= vertex_count) {
        internal_error("polygon::render_one_line v < 0 || v >= vertex_count!");
    }
    if ((forward && v == vertex_count - 1) || (!forward && v == 0)) {
        // Wrap around the first and last vertices
        render_line(vertices[vertex_count - 1], vertices[0], dotted);
    } else {
        // Normal case
        if (forward) {
            render_line(vertices[v], vertices[v + 1], dotted);
        } else {
            render_line(vertices[v - 1], vertices[v], dotted);
        }
    }
}

// Draw an entire polygon
void polygon::render_outline() {
    if (vertex_count < 3 || vertex_count > POLYGON_MAX_VERTICES) {
        internal_error("polygon::render_outline vertex_count < 3 || vertex_count > POLYGON_MAX_VERTICES!");
    }
    for (int i = 0; i < vertex_count; i++) {
        render_one_line(i, true, 0);
    }
}

// Duplicate a vertex. Returns true if success
bool polygon::insert_vertex(int v) {
    if (vertex_count + 1 > POLYGON_MAX_VERTICES) {
        dialog("You cannot add more points to this polygon!");
        return 0;
    }
    if (v >= vertex_count) {
        internal_error("polygon::insert_vertex v >= vertex_count!");
    }

    // Reallocate more memory for new vertices
    if (vertex_count >= allocated_vertices) {
        allocated_vertices += 10;
        vect2* new_vertices = new vect2[allocated_vertices];
        for (int i = 0; i < allocated_vertices; i++) {
            new_vertices[i].x = 0;
            new_vertices[i].y = 0;
        }
        for (int i = 0; i < vertex_count; i++) {
            new_vertices[i].x = vertices[i].x;
            new_vertices[i].y = vertices[i].y;
        }
        delete vertices;
        vertices = new_vertices;
    }

    // Duplicate the vertex
    for (int i = vertex_count - 1; i >= v; i--) {
        vertices[i + 1].x = vertices[i].x;
        vertices[i + 1].y = vertices[i].y;
    }
    vertex_count++;
    return 1;
}

// Delete vertex
void polygon::delete_vertex(int v) {
    if (v < 0 || v >= vertex_count) {
        internal_error("polygon::delete_vertex v < 0 || v >= vertex_count!");
    }
    if (vertex_count <= 3) {
        return;
    }
    for (int i = v; i < vertex_count - 1; i++) {
        vertices[i].x = vertices[i + 1].x;
        vertices[i].y = vertices[i + 1].y;
    }
    vertex_count--;
}

// Get the closest vertex to the coordinates, and return the distance
double polygon::get_closest_vertex(double x, double y, int* pv) {
    double distance = 1000000000000000.0;
    *pv = 0;
    for (int i = 0; i < vertex_count; i++) {
        double dx = vertices[i].x - x;
        double dy = vertices[i].y - y;
        double new_distance = dx * dx + dy * dy;
        if (new_distance < distance) {
            distance = new_distance;
            *pv = i;
        }
    }
    return sqrt(distance);
}

// Count the number of times r1->v1 intersects with the polygon
int polygon::count_intersections(vect2 r1, vect2 v1) {
    int intersections = 0;
    for (int i = 0; i < vertex_count; i++) {
        double x1 = vertices[i].x;
        double y1 = vertices[i].y;
        double x2, y2;
        if (i < vertex_count - 1) {
            x2 = vertices[i + 1].x;
            y2 = vertices[i + 1].y;
        } else {
            x2 = vertices[0].x;
            y2 = vertices[0].y;
        }
        vect2 r2(x1, y1);
        vect2 v2 = vect2(x2, y2) - r2;
        if (segments_intersect(r1, v1, r2, v2)) {
            intersections++;
        }
    }
    return intersections;
}

// Return 1 if r1->v1 intersects with the polygon
// Return the intersection coordinate pintersection
// Ignore the line at skip_v
bool polygon::find_intersection_point(vect2 r1, vect2 v1, int skip_v, vect2* pintersection) {
    double minx;
    if (v1.x >= 0) {
        minx = r1.x;
    } else {
        minx = r1.x + v1.x;
    }
    double maxx;
    if (v1.x >= 0) {
        maxx = r1.x + v1.x;
    } else {
        maxx = r1.x;
    }
    double miny;
    if (v1.y >= 0) {
        miny = r1.y;
    } else {
        miny = r1.y + v1.y;
    }
    double maxy;
    if (v1.y >= 0) {
        maxy = r1.y + v1.y;
    } else {
        maxy = r1.y;
    }

    for (int i = 0; i < vertex_count; i++) {
        if (i == skip_v) {
            continue;
        }
        if (skip_v >= 0) {
            if (skip_v == 0) {
                if (i == vertex_count - 1) {
                    continue;
                }
            } else {
                if (i == skip_v - 1) {
                    continue;
                }
            }
            if (skip_v == vertex_count - 1) {
                if (i == 0) {
                    continue;
                }
            } else {
                if (i == skip_v + 1) {
                    continue;
                }
            }
        }

        double x1 = vertices[i].x;
        double y1 = vertices[i].y;
        double x2, y2;
        if (i < vertex_count - 1) {
            x2 = vertices[i + 1].x;
            y2 = vertices[i + 1].y;
        } else {
            x2 = vertices[0].x;
            y2 = vertices[0].y;
        }

        if ((x1 < minx && x2 < minx) || (x1 > maxx && x2 > maxx) || (y1 < miny && y2 < miny) ||
            (y1 > maxy && y2 > maxy)) {
            continue;
        }

        vect2 r2(x1, y1);
        vect2 v2 = vect2(x2, y2) - r2;
        if (segments_intersect_strict(r1, v1, r2, v2)) {
            *pintersection = lines_intersection(r1, v1, r2, v2);
            return 1;
        }
    }
    return 0;
}

// Load a polygon from a file
polygon::polygon(FILE* h, int version) {
    vertex_count = 0;
    allocated_vertices = 0;
    vertices = nullptr;
    is_grass = 0;

    bool grass_v1 = false;
    bool grass_v2 = false;
    if (version >= 8) {
        grass_v1 = true;
    }
    if (version >= 12) {
        grass_v2 = true;
    }
    if (grass_v1) {
        if (fread(&is_grass, 1, sizeof(is_grass), h) != sizeof(is_grass)) {
            internal_error("polygon::polygon: Failed to read file!");
        }
        if (!grass_v2 && is_grass) {
            // POT08-POT11: https://gitlab.com/sunlelma/VerzioPOTXX
            // Discard this data
            char tmp[20];
            if (fread(&tmp, 1, 10, h) != 10) {
                internal_error("polygon::polygon: Failed to read file!");
            }
            if (fread(&tmp, 1, 10, h) != 10) {
                internal_error("polygon::polygon: Failed to read file!");
            }
            if (fread(&tmp, 1, 10, h) != 10) {
                internal_error("polygon::polygon: Failed to read file!");
            }
            if (fread(&tmp, 1, 4, h) != 4) {
                internal_error("polygon::polygon: Failed to read file!");
            }
            if (fread(&tmp, 1, 4, h) != 4) {
                internal_error("polygon::polygon: Failed to read file!");
            }
        }
    }

    if (fread(&vertex_count, 1, sizeof(vertex_count), h) != sizeof(vertex_count)) {
        internal_error("polygon::polygon: Failed to read file!");
    }

    if (vertex_count < 3 || vertex_count > POLYGON_MAX_VERTICES) {
        internal_error("polygon::polygon vertex_count < 3 || vertex_count > POLYGON_MAX_VERTICES!");
    }

    allocated_vertices = vertex_count + 10;
    vertices = new vect2[allocated_vertices];
    for (int i = 0; i < allocated_vertices; i++) {
        vertices[i].x = 0;
        vertices[i].y = 0;
    }
    if (fread(vertices, 1, sizeof(vect2) * vertex_count, h) != sizeof(vect2) * vertex_count) {
        internal_error("polygon::polygon: Failed to read file!");
    }
}

// Write a polygon to file
void polygon::save(FILE* h, topol* ptop) {
    if (fwrite(&is_grass, 1, sizeof(is_grass), h) != sizeof(is_grass)) {
        internal_error("polygon::save: Failed to write to file!");
    }
    if (!is_grass) {
        // Swap orientation of polygon if necessary to correctly display as a ground or sky polygon
        bool sky = ptop->is_sky(this, nullptr);
        bool clockwise = orientation_is_clockwise();
        if ((sky && clockwise) || (!sky && !clockwise)) {
            for (int i = 0; i < vertex_count / 2; i++) {
                int j = vertex_count - 1 - i;
                vect2 tmpv = vertices[i];
                vertices[i] = vertices[j];
                vertices[j] = tmpv;
            }
        }
    }

    if (fwrite(&vertex_count, 1, sizeof(vertex_count), h) != sizeof(vertex_count)) {
        internal_error("polygon::save: Failed to write to file!");
    }
    if (fwrite(vertices, 1, sizeof(vect2) * vertex_count, h) != sizeof(vect2) * vertex_count) {
        internal_error("polygon::save: Failed to write to file!");
    }
}

// Disallow angle pa->b->c to be less than 0.0000002 radians
// Move point pa until the angle is greater than 0.0000002
// Return the angle
static double get_and_fix_angle(vect2* pa, vect2 b, vect2 c) {
    while (true) {
        // pa->b
        double dy1 = pa->y - b.y;
        double dx1 = pa->x - b.x;
        if (dy1 == 0.0 && dx1 == 0.0) {
            internal_error("get_and_fix_angle dx1/dy1 == 0.0!");
        }
        double angle1 = atan2(dy1, dx1);
        // c->b
        double dy2 = c.y - b.y;
        double dx2 = c.x - b.x;
        if (dy2 == 0.0 && dx2 == 0.0) {
            internal_error("get_and_fix_angle dx2/dy2 == 0.0!");
        }
        double angle2 = atan2(dy2, dx2);
        // Get angle
        double angle = angle1 - angle2;
        if (angle < 0) {
            angle += 2 * Pi;
        }
        if (angle > 2 * Pi - 0.0000001) {
            angle -= 2 * Pi;
        }
        if (angle < 0.0000002) {
            // Move pa perpendicularly to the line
            static const double displacement = 0.0002;
            vect2 perpendicular = *pa - b;
            perpendicular = rotate_90_degrees(perpendicular);
            perpendicular.normalize();
            *pa = *pa + perpendicular * displacement;
            continue;
        }
        return angle;
    }
}

// If two points are too close, randomly move the first point until minimum separation is achieved
static void fix_stacked_vertices_(vect2* pa, vect2* pb) {
    static const double displacement = 0.0002;
    if (fabs(pa->x - pb->x) < 0.0000002 && fabs(pa->y - pb->y) < 0.0000002) {
        pa->x += displacement + displacement * random_range(1000) / 1200.0;
        pa->y += displacement + displacement * random_range(1000) / 1200.0;
    }
}

// Check the entire polygon for two points that are too close to each other, and move them apart if necessary
void polygon::fix_stacked_vertices() {
    for (int i = 0; i < vertex_count; i++) {
        if (i < vertex_count - 1) {
            fix_stacked_vertices_(&vertices[i], &vertices[i + 1]);
        } else {
            fix_stacked_vertices_(&vertices[i], &vertices[0]);
        }
    }
}

// Return true if a polygon is clockwise, or false if clockwise
// Returns false if polygon is self-intersecting
// Also fix any angles that are too small
// The function would seem like it actually checks counter-clockwise, but remember that the y-axis is inverted (negative
// y is up)
bool polygon::orientation_is_clockwise() {
    // Calculate the sum of all angles (fixing too narrow angles at the same time)
    double sum = 0.0;
    for (int i = 0; i < vertex_count - 2; i++) {
        sum += get_and_fix_angle(&vertices[i], vertices[i + 1], vertices[i + 2]);
    }
    sum += get_and_fix_angle(&vertices[vertex_count - 2], vertices[vertex_count - 1], vertices[0]);
    sum += get_and_fix_angle(&vertices[vertex_count - 1], vertices[0], vertices[1]);
    // Check the orientation of the polygon
    double normalized_angle = sum - vertex_count * Pi;
    if (fabs(fabs(normalized_angle) - 2 * Pi) > 0.1) {
        // Probably a self-intersecting polygon, return false for fun
        return false;
    }
    if (normalized_angle > 0.0) {
        // Angle ~= 2*Pi, counter-clockwise
        return false;
    } else {
        // Angle ~= -2*Pi, clockwise
        return true;
    }
}

// TODO unused: Get the centerpoint of a polygon
vect2 polygon::center() {
    vect2 center(0.0, 0.0);
    for (int i = 0; i < vertex_count; i++) {
        center = center + vertices[i];
    }
    center = center * (1.0 / vertex_count);
    return center;
}

// Update the bounding box px1, py1, px2, py2 to contain all the points of this polygon
void polygon::update_min_max(double* px1, double* py1, double* px2, double* py2) {
    for (int i = 0; i < vertex_count; i++) {
        double x = vertices[i].x;
        double y = vertices[i].y;
        if (*px1 > x) {
            *px1 = x;
        }
        if (*py1 > y) {
            *py1 = y;
        }
        if (*px2 < x) {
            *px2 = x;
        }
        if (*py2 < y) {
            *py2 = y;
        }
    }
}

// Calculate checksum of the polygon
double polygon::checksum() {
    double sum = 0;
    for (int i = 0; i < vertex_count; i++) {
        sum += vertices[i].x;
        sum += vertices[i].y;
    }
    return sum;
}
