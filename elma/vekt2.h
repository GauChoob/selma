#pragma once

class vect2 {
  public:
    double x, y;
    vect2(void);
    vect2(double, double);
    vect2 operator+(vect2);
    vect2 operator-(vect2);
    double operator*(vect2);
    double operator%(vect2); // Unused
    void normalize(void);
    void rotate(double rotation);
};

vect2 operator*(double, vect2);
vect2 operator*(vect2, double);
double abs(vect2);
vect2 get_unit_vector(vect2);
vect2 rotate_90_degrees(vect2);
vect2 rotate_negative_90_degrees(vect2);

double square_root(double x);

vect2 lines_intersection(vect2 r1, vect2 v1, vect2 r2, vect2 v2);
double point_segment_distance(vect2 point_r, vect2 segment_r, vect2 segment_v);
double point_line_distance(vect2 point_r, vect2 line_r, vect2 line_v);
vect2 circles_intersection(vect2 r1, vect2 r2, double radius1, double radius2);

bool segments_intersect(vect2 r1, vect2 v1, vect2 r2, vect2 v2);
bool segments_intersect_strict(vect2 r1, vect2 v1, vect2 r2, vect2 v2);

bool line_circle_intersection(vect2 line_r, vect2 line_v, vect2 circle_r, double circle_radius,
                              vect2* pintersection_point);

extern vect2 Vect2i, Vect2j, Vect2null;