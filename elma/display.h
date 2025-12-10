#pragma once

#include "vekt2.h"

extern bool RedrawingEntireTopol;

extern int EditorMenuX;
extern int EditorMenuY;

double pixel_to_meter_x(int x);
double pixel_to_meter_y(int y);
int meter_to_pixel_x(double x);
int meter_to_pixel_y(double y);
vect2 pixel_to_meter(int x, int y);

void zoom(vect2 center, double xsize_meters);
void zoom_out();
void zoom_in(int x1, int y1, int x2, int y2);
void zoom_fill();

double get_zoom_value();
double get_10_pixels_in_meters();

void render_line(vect2 p1, vect2 p2, bool dotted);
