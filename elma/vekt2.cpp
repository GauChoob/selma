#include "vekt2.h"
#include "w_v.h"
#include "all.h"

// Unit vectors
vect2 Vect2i(1, 0), Vect2j(0, 1), Vect2null(0, 0);

vect2 operator*(double x, vect2 a) { return vect2(a.x * x, a.y * x); }

vect2 operator*(vect2 a, double x) { return vect2(a.x * x, a.y * x); }

vect2::vect2() { x = y = 0; }

vect2::vect2(double xp, double yp) {
    x = xp;
    y = yp;
}

vect2 vect2::operator+(vect2 a) { return vect2(x + a.x, y + a.y); }

vect2 vect2::operator-(vect2 a) { return vect2(x - a.x, y - a.y); }

double vect2::operator*(vect2 a) { return x * a.x + y * a.y; }

// TODO Unused:
double vect2::operator%(vect2 b) { return x * b.y - y * b.x; }

// Rotate a vector by radians
void vect2::rotate(double rotation) {
    double a = sin(rotation);
    double b = cos(rotation);
    double xo = x;
    x = b * x - a * y;
    y = a * xo + b * y;
}

// Get the vector's length
double abs(vect2 a) { return square_root(a.x * a.x + a.y * a.y); }

// Return a unit vector from the current vector
vect2 get_unit_vector(vect2 a) { return a * (1 / abs(a)); }

// Convert the vector to a unit vector
void vect2::normalize() {
    double inverse_length = 1 / abs(*this);
    x *= inverse_length;
    y *= inverse_length;
}

// Rotate the vector by 90 degrees
vect2 rotate_90_degrees(vect2 in) { return vect2(-in.y, in.x); }

// Rotate the vector by negative 90 degrees
vect2 rotate_negative_90_degrees(vect2 in) { return vect2(in.y, -in.x); }

// Get the square root
double square_root(double a) {
    // No imaginary numbers
    if (a < 0) {
        internal_error("square_root negative param!");
        return 1;
    }
    double x1 = sqrt(a);
    if (x1 == 0) {
        return 0;
    }
    // Apply Newton's method... even though we have a pretty perfect value from sqrt() function
    return .5 * (x1 + a / x1);
}

// Get the intersection point between two infinite lines
vect2 lines_intersection(vect2 r1, vect2 v1, vect2 r2, vect2 v2) {
    vect2 n = rotate_90_degrees(v1);
    double nv2 = n * v2;
    if (fabs(nv2) < 0.00000001) {
        // Parallel lines, no true intersection point
        if (v1 * v2 < 0) {
            r2 = r2 + v2;
            v2 = Vect2null - v2;
        }
        if ((r2 - r1) * v1 > 0) {
            return r2;
        } else {
            return r1;
        }
    }
    // Calculate intersection point
    v1.normalize();
    v2.normalize();
    nv2 = n * v2;
    double nr21 = n * (r2 - r1);
    return r2 - v2 * (nr21 / nv2);
}

// Get the distance between a point and line segment
double point_segment_distance(vect2 point_r, vect2 segment_r, vect2 segment_v) {
    vect2 rr = point_r - segment_r;
    double scalar = segment_v * rr;
    if (scalar <= 0) {
        return abs(rr);
    }
    if (scalar >= segment_v * segment_v) {
        return abs(rr - segment_v);
    }
    vect2 n = rotate_90_degrees(get_unit_vector(segment_v));
    return fabs(n * rr);
}

// Get the distance between a point and infinite line
double point_line_distance(vect2 point_r, vect2 line_r, vect2 line_v) {
    vect2 rr = point_r - line_r;
    vect2 n = rotate_90_degrees(get_unit_vector(line_v));
    return fabs(n * rr);
}

// Get one intersection point of two circles
vect2 circles_intersection(vect2 r1, vect2 r2, double radius1, double radius2) {
    vect2 v = r2 - r1;
    double distance = abs(v);
    // If the circles don't intersect, resize the circles so they intersect anyways
    if (distance >= radius1 + radius2) {
        distance = radius1 + radius2 - 0.000001;
    }
    if (radius1 >= distance + radius2) {
        radius1 = distance + radius2 - 0.00001;
    }
    if (radius2 >= radius1 + distance) {
        radius2 = distance + radius1 - 0.00001;
    }
    vect2 v_unit = v * (1 / distance);
    vect2 normal = rotate_90_degrees(v_unit);

    double x = (radius1 * radius1 - radius2 * radius2 + distance * distance) / (2.0 * distance);
    double m = square_root(radius1 * radius1 - x * x);

    vect2 r = r1 + x * v_unit + m * normal;
    return r;
}

// Returns 1 if infinite line and line segment truly intersect
static bool line_segment_intersect(vect2 line_v, vect2 segment_r, vect2 segment_v) {
    // Check if segment_r and segment_r + segment_v are on the same or opposite sides of the infinite line line_v
    vect2 normal = rotate_90_degrees(line_v);
    int first_side = segment_r * normal > 0;
    int second_side = (segment_r + segment_v) * normal > 0;
    if ((first_side && !second_side) || (!first_side && second_side)) {
        return true;
    }
    return false;
}

// Returns 1 if infinite line and line segment intersect. Strict: if the segment almost crosses the infinite line, we
// still pretend there is an intersection.
static bool line_segment_intersect_strict(vect2 v1, vect2 r2, vect2 v2) {
    static double tolerance = 0.00000001;
    vect2 norm = rotate_90_degrees(v1);
    // Get the side of segment_r compared to the infinite line line_v
    // If the distance from segment_r to line_v is less than the tolerance, then consider there to be an intersection
    int first_side = 0;
    double first_side_distance = r2 * norm;
    if (first_side_distance > tolerance) {
        first_side = 1;
    }
    if (first_side_distance < -tolerance) {
        first_side = -1;
    }
    // Get the side of segment_r + segment_v compared to the infinite line line_v
    // If the distance from segment_r + segment_v to line_v is less than the tolerance, then consider there to be an
    // intersection
    int second_side = 0;
    double second_side_distance = (r2 + v2) * norm;
    if (second_side_distance > tolerance) {
        second_side = 1;
    }
    if (second_side_distance < -tolerance) {
        second_side = -1;
    }
    // Check if segment_r and segment_r + segment_v are on the same or opposite sides of the infinite line line_v
    if ((first_side == -1 && second_side == -1) || (first_side == 1 && second_side == 1)) {
        return false;
    }
    return true;
}

// Returns 1 if two line segments intersect
bool segments_intersect(vect2 r1, vect2 v1, vect2 r2, vect2 v2) {
    if (line_segment_intersect(v1, r2 - r1, v2) && line_segment_intersect(v2, r1 - r2, v1)) {
        return true;
    }
    return false;
}

// Returns 1 if two line segments intersect or are super close to each other
bool segments_intersect_strict(vect2 r1, vect2 v1, vect2 r2, vect2 v2) {
    if (line_segment_intersect_strict(v1, r2 - r1, v2) && line_segment_intersect_strict(v2, r1 - r2, v1)) {
        return true;
    }
    return false;
}

// Returns 1 if an infinite line and circle intersect, and return the intersection_point
bool line_circle_intersection(vect2 line_r, vect2 line_v, vect2 circle_r, double circle_radius,
                              vect2* pintersection_point) {
    vect2 r = circle_r - line_r;
    line_v.normalize();
    vect2 k = line_v * (line_v * r);
    double distance = point_line_distance(circle_r, line_r, line_v);
    double squared = circle_radius * circle_radius - distance * distance;
    if (squared < 0.0) {
        return false;
    }
    double t = sqrt(squared);
    *pintersection_point = line_r + k - line_v * t;
    return true;
}
