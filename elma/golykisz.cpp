#include "golykisz.h"
#include "golyok.h"
#include "golyutk.h"
#include "all.h"

// Background Balls Calculate

// Returns the time of the next expected collision between ball-ball or ball-wall
double get_next_collision_time(int* px, int* py) {
    double closest_collision_time = NoCollisionTime;
    *px = 0;
    *py = 1;

    for (int i = 0; i < BallCount; i++) {
        // Check collision between two balls
        for (int j = i + 1; j < BallCount; j++) {
            // Update collision time if unknown
            if (CollisionTimeLookup[i][j] < -1.0) {
                CollisionTimeLookup[i][j] = get_ball_ball_collision_time(&Balls[i], &Balls[j]);
            }
            // Grab the earliest collision
            if (CollisionTimeLookup[i][j] < closest_collision_time) {
                closest_collision_time = CollisionTimeLookup[i][j];
                *px = i;
                *py = j;
            }
        }
        // Check collisions between ball and walls
        for (int j = BallCount; j < BallCount + WALL_COUNT; j++) {
            // Update collision time if unknown
            if (CollisionTimeLookup[i][j] < -1.0) {
                CollisionTimeLookup[i][j] = get_ball_wall_collision_time(&Balls[i], (wall_id)(j - BallCount));
            }
            // Grab the earliest collision
            if (CollisionTimeLookup[i][j] < closest_collision_time) {
                closest_collision_time = CollisionTimeLookup[i][j];
                *px = i;
                *py = j;
            }
        }
    }
    // Return the time of the earliest collision
    return CollisionTimeLookup[*px][*py];
}

// Do collision between x and y
void collide_two_objects(int x, int y) {
    if (y < BallCount) {
        // Ball-Ball collision
        simulate_ball_ball_collision(&Balls[x], &Balls[y], CollisionTimeLookup[x][y]);
        // Reset all collision times of x and y to unknown
        for (int i = 0; i < BallCount + WALL_COUNT; i++) {
            CollisionTimeLookup[x][i] = UNKNOWN_COLLISION_TIME;
            CollisionTimeLookup[y][i] = UNKNOWN_COLLISION_TIME;
            if (i < BallCount) {
                // (if i is not a wall)
                CollisionTimeLookup[i][x] = UNKNOWN_COLLISION_TIME;
                CollisionTimeLookup[i][y] = UNKNOWN_COLLISION_TIME;
            }
        }
    } else {
        // Ball-Wall collision
        simulate_ball_wall_collision(&Balls[x], (wall_id)(y - BallCount), CollisionTimeLookup[x][y]);
        // Reset collision times of x to unknown
        for (int i = 0; i < BallCount + WALL_COUNT; i++) {
            CollisionTimeLookup[x][i] = UNKNOWN_COLLISION_TIME;
            if (i < BallCount) {
                // (if i is not a wall)
                CollisionTimeLookup[i][x] = UNKNOWN_COLLISION_TIME;
            }
        }
    }
}