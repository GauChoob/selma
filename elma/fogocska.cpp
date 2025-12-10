#include "fogocska.h"
#include "adatok.h"
#include "vekt2.h"
#include "all.h"

// Flag Tag

bool FlagTagAHasFlag = false;
bool FlagTagAStarts = true;
bool FlagTagImmunity = false;
double FlagTagElapsedTime = -1.0;
double FlagTimeA = 0.0;
double FlagTimeB = 0.0;

static double WheelDistanceSquared = 0.64; // == 0.8 * 0.8;
static double ImmunityDistanceSquared = 1.2 * 1.2;

// Reset Flag Tag for a new run
void flagtag_reset() {
    FlagTagAHasFlag = FlagTagAStarts;
    FlagTagAStarts = !FlagTagAStarts;
    FlagTagImmunity = true;
    FlagTimeA = 0.0;
    FlagTimeB = 0.0;
    FlagTagElapsedTime = 0.0;
}

// Check to see whether two points are within the specified distance to each other
static bool points_within_distance(vect2* pr1, vect2* pr2, double distance_squared) {
    double dx = pr1->x - pr2->x;
    double dy = pr1->y - pr2->y;
    if (dx * dx + dy * dy < distance_squared) {
        return true;
    }
    return false;
}

// Update flag tag status
void flagtag(double time) {
    if (FlagTagImmunity) {
        // Disable immunity
        if (!(points_within_distance(&Pmot1->left_wheel.r, &Pmot2->left_wheel.r, ImmunityDistanceSquared) ||
              points_within_distance(&Pmot1->left_wheel.r, &Pmot2->right_wheel.r, ImmunityDistanceSquared) ||
              points_within_distance(&Pmot1->right_wheel.r, &Pmot2->left_wheel.r, ImmunityDistanceSquared) ||
              points_within_distance(&Pmot1->right_wheel.r, &Pmot2->right_wheel.r, ImmunityDistanceSquared))) {
            FlagTagImmunity = false;
        }
    } else {
        // Swap the flag
        if (points_within_distance(&Pmot1->left_wheel.r, &Pmot2->left_wheel.r, WheelDistanceSquared) ||
            points_within_distance(&Pmot1->left_wheel.r, &Pmot2->right_wheel.r, WheelDistanceSquared) ||
            points_within_distance(&Pmot1->right_wheel.r, &Pmot2->left_wheel.r, WheelDistanceSquared) ||
            points_within_distance(&Pmot1->right_wheel.r, &Pmot2->right_wheel.r, WheelDistanceSquared)) {
            FlagTagImmunity = true;
            FlagTagAHasFlag = !FlagTagAHasFlag;
        }
    }
    // Give the time to the current flag holder
    if (FlagTagAHasFlag) {
        FlagTimeA += time - FlagTagElapsedTime;
        FlagTagElapsedTime = time;
    } else {
        FlagTimeB += time - FlagTagElapsedTime;
        FlagTagElapsedTime = time;
    }
}

// Update flag tag status for replays
void flagtag_replay(double time) {
    // Give the time to the current flag holder
    if (FlagTagAHasFlag) {
        FlagTimeA += time - FlagTagElapsedTime;
        FlagTagElapsedTime = time;
    } else {
        FlagTimeB += time - FlagTagElapsedTime;
        FlagTagElapsedTime = time;
    }
}