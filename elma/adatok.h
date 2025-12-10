#pragma once

#include "vekt2.h"

class recorder;

/* A bike component: Bike, Left wheel, Right wheel */
struct rigidbody {
    char name[30];           // Name - TODO we can delete this
    double rotation;         // Rotation
    double angular_velocity; // Angular velocity
    double radius;           // Radius
    double mass;             // Mass
    double inertia;          // Moment of inertia
    vect2 r;                 // Position
    vect2 v;                 // Velocity
};

/* Physical bike properties */
struct motorst {
    rigidbody bike;                         // Bike
    rigidbody left_wheel;                   // Left wheel
    rigidbody right_wheel;                  // Right wheel
    vect2 head_r;                           // Head position
    int flipped_bike;                       // 1 if facing right, else 0
    int flipped_gravity;                    // 1 if upside down, else 0
    int gravity_direction;                  // 0=Up, 1=Down, 2=Left, 3=Right
    vect2 body_r;                           // Body position
    vect2 body_v;                           // Body velocity
    int apple_count;                        // Apples collected
    int prev_brake;                         // 1 if brake held on previous frame, else 0
    double left_wheel_brake_rotation;       // Left wheel untensioned brake rotation
    double right_wheel_brake_rotation;      // Right wheel untensioned brake rotation
    int is_volting_right;                   // 1 if currently volting right, else 0
    int is_volting_left;                    // 1 if currently volting left, else 0
    double right_volt_time;                 // Right volt start time
    double left_volt_time;                  // Left volt start time
    double angular_velocity_pre_right_volt; // Right volt pre-volt angular velocity
    double angular_velocity_pre_left_volt;  // Left volt pre-volt angular velocity
};

extern double GroundEscapeVelocity, WheelDeformationLength, Grav;
extern double TwoPointDiscriminationDistance;

extern double VoltDelay;
extern double LevelEndDelay;

extern double SpringTensionCoefficient, SpringResistanceCoefficient;

extern double HeadRadius;

extern double MetersToPixels, PixelsToMeters;
extern int MinimapScaleFactor;

extern double LeftWheelDX, LeftWheelDY, RightWheelDX, RightWheelDY, BodyDY;

extern motorst* Pmot1;
extern motorst* Pmot2;

extern double ObjectRadius;
extern double WheelBackgroundRenderRadius;

void init_physics_data();
void init_motor(motorst* pmot);
void encode_framecount(recorder* prec);