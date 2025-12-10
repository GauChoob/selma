#pragma once

#include "recorder.h"

enum BikeState {
    BIKE_DEAD = 0,
    BIKE_WIN = 1,
    BIKE_NORMAL = 2,
};

/* Contains info about turning and camera position. This can be as a result of
 * pressing Turn or from grabbing a Gravity Up apple */
struct turning_data {
    bool flipped;                // Direction == Right
    double bike_turn_start;      // Time of start of kuski turn animation
    double camera_turn_start;    // Time of start of camera movement
    double camera_turn_position; // Camera position (0.0 = to the right, 1.0 = to the left)
    double bike_turn_position;   // Turn percentage (0.0 = start, 1.0 = end)
};

/* Contains information about the bike and rendering options */
struct bike_metadata {
    bike_sound sound;                  // Sound data (gas + squeak)
    double surlero_unused;             // unused, replaced by inf
    double frekvencia_unused;          // unused, replaced by inf
    double volt_start_time;            // Time of last volt
    bool is_right_volt;                // 1 if last volt is right volt, else 0
    bool player_visibility;            // 1 if player is visible (for multiplayer)
    bool turn_key_previous;            // 1 if you pressed Space on the previous frame
    bool minimap_key_previous;         // 1 if you pressed V on the previous frame
    bool time_key_previous;            // 1 if you pressed T on the previous frame
    bool visibility_key_previous;      // 1 if you pressed 1/2 on the previous frame
    double arm_position;               // Arm movement (1.0 = start, 0.0 = end)
    turning_data bike_flipped_data;    // Bike turn/camera movement from Spacebar
    turning_data gravity_flipped_data; // Camera movement from Gravity Up
};

extern bool Single;
extern bool ScreenshotRequested;
extern bool FlagTag;
extern int WhoDiedFirst;
extern bool Player1GotFlower;

int game_loop(const char* filename);
int replay_loop(const char* filename, bool restore_player_visibility);