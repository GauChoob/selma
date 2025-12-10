#pragma once

#include "vekt2.h"
#include <cstdio>

// Completely arbitrary limit that we can increase as much as we want
#define POLYGON_MAX_VERTICES 1000
#define POLYGON_MAX_VERTICES_STRING "1000"

class topol;

class polygon {
    int allocated_vertices;

  public:
    int vertex_count;
    vect2* vertices;
    int is_grass; // Keep this is an int for maximum compatibility, as sizeof bool is less well defined

    polygon();
    polygon(FILE* h, int version);
    ~polygon();

    void save(FILE* h, topol* ptop);
    void update_vertex_position(int v, double x, double y);
    void render_one_line(int v, bool forward, bool dotted = false);
    void render_outline();
    bool insert_vertex(int v);
    void delete_vertex(int v);
    double get_closest_vertex(double x, double y, int* pv);
    int count_intersections(vect2 r1, vect2 v1);
    bool find_intersection_point(vect2 r1, vect2 v1, int skip_v, vect2* pintersection);
    bool orientation_is_clockwise();
    vect2 center();
    void update_min_max(double* px1, double* py1, double* px2, double* py2);
    double checksum();
    void fix_stacked_vertices();
};