#include "adatok.h"
#include "recorder.h"
#include "all.h"

// Physics Engine Constant Values

static motorst Motorst1, Motorst2;
motorst* Pmot1 = &Motorst1;
motorst* Pmot2 = &Motorst2;

double GroundEscapeVelocity;
double WheelDeformationLength;
double Grav; // m/s^2

// Minimum distance between two vertices to be considered separate points
double TwoPointDiscriminationDistance;

double VoltDelay;
double LevelEndDelay;

double SpringTensionCoefficient;    // N/M
double SpringResistanceCoefficient; // N/(m/s)

double HeadRadius;

// Relative position of wheels and head to bike
double LeftWheelDX, LeftWheelDY, RightWheelDX, RightWheelDY, BodyDY;

double ObjectRadius = 0.4;
double WheelBackgroundRenderRadius = 0.395;

double MetersToPixels;       // Elmameters to pixels conversion factor
double PixelsToMeters;       // Pixels to elmameters conversion factor
int MinimapScaleFactor = 10; // Minimap pixels to main view pixels

// Reset a bike's properties back to default settings
void init_motor(motorst* pmot) {
    // Turn, gravity, brake button
    pmot->flipped_bike = 0;
    pmot->flipped_gravity = 0;
    pmot->gravity_direction = 1;
    pmot->prev_brake = 0;

    // Bike body
    strcpy(pmot->bike.name, "Test elso");
    pmot->bike.rotation = 0.0;
    pmot->bike.angular_velocity = 0.0;
    pmot->bike.radius = 0.3;
    pmot->bike.mass = 200.0;
    // inertia = mass * r*r;
    pmot->bike.inertia = 200.0 * 0.55 * 0.55;
    pmot->bike.r = vect2(2.75, 3.6);
    pmot->bike.v = vect2(0.0, 0.0);

    // Left wheel
    strcpy(pmot->left_wheel.name, "Kerek elso");
    pmot->left_wheel.rotation = 0.0;
    pmot->left_wheel.angular_velocity = 0.0;
    pmot->left_wheel.radius = 0.4;
    pmot->left_wheel.mass = 10.0;
    pmot->left_wheel.inertia = 0.32;
    pmot->left_wheel.r = vect2(1.9, 3.0);
    pmot->left_wheel.v = vect2(0.0, 0.0);

    // Right wheel
    strcpy(pmot->right_wheel.name, "Kerek hatso");
    pmot->right_wheel.rotation = 0.0;
    pmot->right_wheel.angular_velocity = 0.0;
    pmot->right_wheel.radius = 0.4;
    pmot->right_wheel.mass = 10.0;
    pmot->right_wheel.inertia = 0.32;
    pmot->right_wheel.r = vect2(3.6, 3.0);
    pmot->right_wheel.v = vect2(0.0, 0.0);

    // Kuski body
    pmot->body_r = vect2(2.75, 4.04);
    pmot->body_v = vect2(0.0, 0.0);
}

// Reset the physics engine back to default properties
void init_physics_data() {
    // Reset bikes
    init_motor(Pmot1);
    init_motor(Pmot2);

    // Zoom
    double zoom_factor = 0.48;
    MetersToPixels = zoom_factor * 100.0;
    PixelsToMeters = 1.0 / MetersToPixels;
    MinimapScaleFactor = (int)(MetersToPixels * 0.21);

    // Base physics numbers
    GroundEscapeVelocity = 0.01;
    WheelDeformationLength = 0.005;
    Grav = 10.0; // m/s^2
    TwoPointDiscriminationDistance = 0.1;

    VoltDelay = 0.4;
    LevelEndDelay = 1.0;

    // Bike spring tension and resistance
    SpringTensionCoefficient = 10000.0;   // N/m
    SpringResistanceCoefficient = 1000.0; // N/(m/s)

    HeadRadius = 0.238;

    // Calculate relative wheel positions
    vect2 vtmp = Pmot1->left_wheel.r - Pmot1->bike.r;
    LeftWheelDX = vtmp.x;
    LeftWheelDY = vtmp.y;
    vtmp = Pmot1->right_wheel.r - Pmot1->bike.r; // OBJDIFF: insignificant re-ordering
    RightWheelDX = vtmp.x;
    RightWheelDY = vtmp.y;

    // Calculate relatibe body position
    BodyDY = Pmot1->body_r.y - Pmot1->bike.r.y;
}

// Encode framecount into replay file - into the MSB of the flags
void encode_framecount(recorder* prec) {
    if (prec->framecount < 80) {
        return;
    }
    unsigned int framecount = (unsigned int)(prec->framecount);
    for (int i = 0; i < 32; i++) {
        prec->flags[i + 40] &= 0x7F; // Clear MSB
        if (framecount & 1) {
            prec->flags[i + 40] += 0x80; // Set MSB
        }
        framecount = framecount >> 1;
    }
}