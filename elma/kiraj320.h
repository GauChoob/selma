#pragma once

#include "vekt2.h"

struct bike_metadata;
struct motorst;
struct bike_pictures;
class pic8;

extern int ViewpointWidth;
extern int ViewpointHeight;
extern double AffineScreenTop;
extern double AffineScreenBottom;
extern double AffineScreenLeft;
extern double AffineScreenRight;
extern int ScreenRedrawCounter;
extern int ScreenRedrawCounterInitial;

void increase_screen_size();
void decrease_screen_size();

void calculate_viewpoints(bool splitscreen);
void flip_pic(pic8* ppic);
void render_bike(bool player1, pic8* ppic, double time, vect2 topleft_corner, motorst* pmot, bike_metadata* pmetadata,
                 bike_pictures* pbike);
void render_game(double time, bike_metadata* pmetadata1, bike_metadata* pmetadata2, bool minimap1, bool timer1,
                 bool minimap2, bool timer2);
void render_viewpoint(bool player1, pic8* ppic, double time, motorst* pmot, bike_metadata* pmetadata, bool minimap,
                      bool timer, motorst* pmot_other, bike_metadata* pmetadata_other);
void render_minimap(bool player1, pic8* ppic, double camera_position, vect2 bike_center, motorst* pmot_other);