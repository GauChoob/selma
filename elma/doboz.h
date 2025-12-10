#pragma once

#include "vekt2.h"

class pic8;
class affine_pic;

extern bool StretchEnabled;

void draw_affine_pic(pic8* ppic, affine_pic* paffine, vect2 u, vect2 v, vect2 r);
void set_stretch_transformation_parameters(vect2 bike_centerpoint, vect2 bike_i, double stretch,
                                           double meters_to_pixels);
