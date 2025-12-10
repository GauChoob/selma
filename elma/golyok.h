#pragma once

#include "vekt2.h"

#define BALL_COLUMNS 3
#define BALL_ROWS 3
#define WALL_COUNT 4
#define UNKNOWN_COLLISION_TIME -2.0

enum wall_id { WALL_TOP, WALL_BOTTOM, WALL_RIGHT, WALL_LEFT };

struct ball {
    vect2 keyframe_r;         // Last Keyframe Position
    vect2 current_r;          // Keyframe + Velocity*ElapsedTime
    vect2 v;                  // Velocity
    double keyframe_rotation; // Last Keyframe Rotation
    double current_rotation;  // Keyframe + Speed*ElapsedTime
    double angular_velocity;  // Rotational Speed
    double radius;            // Radius
    double keyframe_time;     // Time of Keyframe
};

extern int BallCount;
extern ball* Balls;
extern double** CollisionTimeLookup;
extern const double NoCollisionTime;

void balls_init();
void balls_simulate(double dt);