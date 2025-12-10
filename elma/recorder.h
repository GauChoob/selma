#pragma once

#include "vekt2.h"
#include "w_high.h"
#include <cstdio>

struct motorst;

#define RECORDER_FRAMERATE 30

/* Bike sound data, only used in valtozok_t */
struct bike_sound {
    double motor_frequency; // Bike gas sound playback multiplier: 1.0-2.0
    char gas;               // 1 if throttling else 0
    double friction_volume; // Bike squeak volume
};

/* Replay event */
struct event {
    double time;     // Time
    short object_id; // If apple event, object id
    char wav_id;     // Sound event id
    float volume;    // Volume (0.0-0.99)
};

int load_replays(const char* filename, bool demo);
void save_replays(const char* filename, int level_id, int flagtag);

void add_event_buffer(WavEventId wav_id, double volume, int object_id);
void reset_event_buffer();
bool get_event_buffer(WavEventId* pwav_id, double* pvolume, int* pobject_id);

/* Recorder flags */
struct recorder_flags {
    unsigned char gas : 1;           // 0: 1 if gas
    unsigned char flipped_bike : 1;  // 1: 1 if faceright
    unsigned char a_has_flag : 1;    // 2: 1 if BikeA has flag
    unsigned char flag_immunity : 1; // 3: 1 if someone has flashing flag
    // 4-7: Last 4 bits are otherwise purposely gibberish
    unsigned char unused : 3;
    // 7: Frames 40-71 contain framecount in little-endian format
    unsigned char framecount : 1;
};

class recorder {
    friend void encode_framecount(recorder* prec);
    friend void menu_replay();
    friend int load_replays(const char* filename, bool demo);
    friend void demo();
    friend void replay_from_prec();
    friend void replay_from_file(const char* filename);

    float* bike_x;                       // Bike X
    float* bike_y;                       // Bike Y
    short* left_wheel_x;                 // Left Wheel X
    short* left_wheel_y;                 // Left Wheel Y
    short* right_wheel_x;                // Right Wheel X
    short* right_wheel_y;                // Right Wheel Y
    short* body_x;                       // Body X
    short* body_y;                       // Body Y
    unsigned char* left_wheel_rotation;  // Left Wheel Rotation (0-249)
    unsigned char* right_wheel_rotation; // Right Wheel Rotation (0-249)
    short* bike_rotation;                // Bike Rotation (0-9999)
    unsigned char* motor_frequency;      // Gas motor sound speed
    unsigned char* friction_volume;      // Bike squeak volume
    union {
        unsigned char* flags;           // Gas/Turn/Flag/Encryption
        recorder_flags* flags_bitfield; // Gas/Turn/Flag/Encryption
    };
    int framecount;          // Total number of frames (currently capped to 108000)
    int end;                 // 1 if you reached the end of a replay, else 0
    event* events;           // Array of events (max 46895)
    int eventcount;          // Total number of events in file
    int current_event_index; // During replay, current event index
    vect2 previous_bike_r;   // Bike position during the previous frame
    double previous_time;    // Previous frame time
    double next_time;        // Next frame time
    int next_frame_index;    // Next frame index
    int flagtag;             // 1 if flagtag else 0
    char levelname[16];      // Filename of current level
  public:
    recorder();
    ~recorder();
    void erase(char* levelname_p);
    void rewind();
    int get_flagtag();
    void set_flagtag(int flagtag_p);
    bool recall_frame(motorst* pmot, double time, bike_sound* pbs);
    void store_frames(motorst* pmot, double time, bike_sound* pbs);

    void store_event(double time, char wav_id, double volume, int object_id);
    bool recall_event(double time, char* pwav_id, double* pvolume, int* pobject_id);

    int load(const char* filename, FILE* h, bool demo);
    void save(const char* filename, FILE* h, int level_id, int flagtag_p);
};

extern recorder* Prec1;
extern recorder* Prec2;

extern int Multirec;