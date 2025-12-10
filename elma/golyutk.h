#pragma once

#include "golyok.h"

struct ball;

double get_ball_ball_collision_time(ball* pb1, ball* pb2);
void simulate_ball_ball_collision(ball* pb1, ball* pb2, double time);
double get_ball_wall_collision_time(ball* pb, wall_id wall);
void simulate_ball_wall_collision(ball* pb, wall_id wall, double time);

extern bool WallsDisabled;