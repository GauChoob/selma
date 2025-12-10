#pragma once

#include "vekt2.h"

struct line;

int get_two_anchor_points(vect2 r, double radius, vect2* ppoint1, vect2* ppoint2, line** ppline1, line** ppline2);