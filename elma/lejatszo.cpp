#include "lejatszo.h"
#include "adatok.h"
#include "dinput.h"
#include "edituj.h"
#include "fogocska.h"
#include "kiraj320.h"
#include "leptet.h"
#include "lgrfile.h"
#include "options.h"
#include "topol.h"
#include "w_dd.h"
#include "w_high.h"
#include "w_k.h"
#include "w_s.h"
#include "w_v.h"
#include "all.h"

// Main gameloop

/* Contains settings about whether to display the timer and map both in-game and
 * in replays. All 4 are booleans (1 or 0) */
struct hud_visibility {
    bool game_minimap;   // Minimap visible in-game
    bool replay_minimap; // Minimap visible in replays
    bool game_time;      // Timer visible in-game
    bool replay_time;    // Timer visible in replays
};

int AppleCount; // Number of apples in the level
bool Single = true;
bool FlagTag = false;

bool ScreenshotRequested = false; // Request Screenshot
int WhoDiedFirst;                 // Who died first (0 = nobody, 1 = first bike, 2 = second bike)
bool Player1GotFlower;            // Who finished the level

hud_visibility HudVisibility1 = {true, false, true, false};
hud_visibility HudVisibility2 = {true, false, true, false};

static const double CameraTurnTime = 0.5; // Camera turn time
static const double BikeTurnTime = 0.35;  // Bike turn time

static bool PreviousPlayer1Visiblity = true;
static bool PreviousPlayer2Visibility = true;

static void sound_init() {
    if (!State->soundon) {
        return;
    }
    if (SoundInitialized) {
        return;
    }
    SoundInitialized = true;
    SoundSuccessfullyInitialized = true;
    Mute = true;
    wavbank_init();
    ds_init(State->secondarybuffer);
}

// Handle object event
static BikeState handle_object_interaction(int object_id, int* papple_count, motorst* pmot) {
    if (object_id < 0 || object_id >= TOPOL_MAX_OBJECTS) {
        internal_error("handle_object_interaction object_id < 0 || object_id >= TOPOL_MAX_OBJECTS!");
    }
    if (!Ptop->objects[object_id]) {
        internal_error("handle_object_interaction !Ptop->objects[object_id]!");
    }
    if (Ptop->objects[object_id]->type == TYPE_KILLER) {
        return BIKE_DEAD;
    }
    if (Ptop->objects[object_id]->type == TYPE_FOOD) {
        // Apple, play sound, get apple and update gravity
        Ptop->objects[object_id]->active = 0;
        *papple_count += 1;
        add_event_buffer(WAV_FOOD, 0.99, -1);
        switch (Ptop->objects[object_id]->gravity) {
        case GRAVITY_UP:
            pmot->gravity_direction = 0;
            break;
        case GRAVITY_DOWN:
            pmot->gravity_direction = 1;
            break;
        case GRAVITY_LEFT:
            pmot->gravity_direction = 2;
            break;
        case GRAVITY_RIGHT:
            pmot->gravity_direction = 3;
            break;
        }
        return BIKE_NORMAL;
    }
    if (Ptop->objects[object_id]->type == TYPE_EXIT && Pmot1->apple_count + Pmot2->apple_count >= AppleCount) {
        // Flower and have enough apples
        return BIKE_WIN;
    }
    return BIKE_NORMAL;
}

// "Internal" physics calculations of a bike
static void physics_subframe(motorst* pmot, player_keys* pkeys, bike_metadata* pmetadata, recorder* prec,
                             int* pfinish_time, bool* pdead, double time, double dt) {
    // Check for volts
    bool right_volt = false;
    bool left_volt = false;
    if (time > pmetadata->volt_start_time + VoltDelay) {
        if (is_key_down(pkeys->right_volt)) {
            right_volt = true;
            pmetadata->volt_start_time = time;
            pmetadata->is_right_volt = true;
            add_event_buffer(WAV_RIGHT_VOLT, 0.99, -1);
        }
        if (is_key_down(pkeys->left_volt)) {
            left_volt = true;
            pmetadata->volt_start_time = time;
            pmetadata->is_right_volt = false;
            add_event_buffer(WAV_LEFT_VOLT, 0.99, -1);
        }
    }

    // Do bike physics
    simulate_bike_physics(pmot, time, dt, is_key_down(pkeys->gas), is_key_down(pkeys->brake), right_volt, left_volt);
    // Check for head death and record object interactions
    if (collect_all_objects_and_check_head_death(pmot) == BIKE_DEAD) {
        // Dead
        pmetadata->sound.friction_volume = 0.0;
        pmetadata->sound.motor_frequency = -1.0;
        pmetadata->sound.gas = 0;
        prec->store_frames(pmot, time, &pmetadata->sound);
        if (Single || !FlagTag) {
            *pdead = true;
            return;
        }

        // Flag tag reset
        init_motor(pmot);
        pmot->bike.r = pmot->bike.r + StartingPositionOffset;
        pmot->left_wheel.r = pmot->left_wheel.r + StartingPositionOffset;
        pmot->right_wheel.r = pmot->right_wheel.r + StartingPositionOffset;
        pmot->body_r = pmot->body_r + StartingPositionOffset;

        bool player_visibility = pmetadata->player_visibility;
        memset(pmetadata, 0, sizeof(*pmetadata));
        pmetadata->bike_flipped_data.camera_turn_start = -1000;
        pmetadata->bike_flipped_data.bike_turn_start = -1000;
        pmetadata->gravity_flipped_data.camera_turn_start = -1000;
        pmetadata->gravity_flipped_data.bike_turn_start = -1000;
        pmetadata->volt_start_time = -100;
        pmetadata->player_visibility = player_visibility;

        if ((pmot == Pmot1 && FlagTagAHasFlag) || (pmot == Pmot2 && !FlagTagAHasFlag)) {
            FlagTagAHasFlag = !FlagTagAHasFlag;
        }
    }

    // Update sound
    pmetadata->sound.friction_volume = get_bike_friction_volume();
    if (pmot->flipped_bike) {
        pmetadata->sound.motor_frequency = fabs(pmot->left_wheel.angular_velocity) * 0.025;
    } else {
        pmetadata->sound.motor_frequency = fabs(pmot->right_wheel.angular_velocity) * 0.025;
    }
    if (pmetadata->sound.motor_frequency > 30.0) {
        pmetadata->sound.motor_frequency = 30.0;
    }
    pmetadata->sound.motor_frequency = 2.0 - exp(-pmetadata->sound.motor_frequency);
    pmetadata->sound.gas = is_key_down(pkeys->gas);

    prec->store_frames(pmot, time, &pmetadata->sound);

    // Handle object interactions
    WavEventId wav_id;
    double volume;
    int object_id;
    while (get_event_buffer(&wav_id, &volume, &object_id)) {
        if (object_id >= 0) {
            BikeState result = handle_object_interaction(object_id, &pmot->apple_count, pmot);
            if (result == BIKE_DEAD) {
                *pdead = true;
            } else if (result == BIKE_WIN) {
                *pfinish_time = (int)(time * 100.0 / (182.0 * 0.0024));
            }
        } else {
            start_wav(wav_id, volume);
        }
        prec->store_event(time, (char)wav_id, volume, object_id);
    }
}

// Update visibility of timer and minimap
static void update_view_settings(player_keys* pkeys, bike_metadata* pmetadata, bool* pminimap, bool* ptime,
                                 bool* pother_player_visibility) {
    if (!pmetadata->visibility_key_previous && is_key_down(pkeys->toggle_visibility)) {
        ScreenRedrawCounter = ScreenRedrawCounterInitial;
        if (!*pother_player_visibility) {
            *pother_player_visibility = true;
            pmetadata->player_visibility = true;
        } else {
            pmetadata->player_visibility = !pmetadata->player_visibility;
        }
    }
    pmetadata->visibility_key_previous = is_key_down(pkeys->toggle_visibility);

    if (!pmetadata->minimap_key_previous && is_key_down(pkeys->toggle_minimap)) {
        *pminimap = !*pminimap;
    }
    pmetadata->minimap_key_previous = is_key_down(pkeys->toggle_minimap);

    if (!pmetadata->time_key_previous && is_key_down(pkeys->toggle_time)) {
        *ptime = !*ptime;
    }
    pmetadata->time_key_previous = is_key_down(pkeys->toggle_time);
}

// Determine camera position from 1.0 (left) to 0.0 (right)
static double update_camera_position(double elapsed_time, bool flipped) {
#ifdef TEST
    if (elapsed_time < 0) {
        internal_error("update_camera_position elapsed_time < 0!");
    }
#endif
    if (flipped) {
        if (elapsed_time > CameraTurnTime) {
            return 0.0;
        }
        return 1.0 - elapsed_time / CameraTurnTime;
    } else {
        if (elapsed_time > CameraTurnTime) {
            return 1.0;
        }
        return elapsed_time / CameraTurnTime;
    }
}

// Calculate turning of bike and camera position
static void update_turning_data(turning_data* pturning, recorder* prec, double time, bool flipped) {
    // New turning?
    if (pturning->flipped != flipped) {
        // Set current time as new turn time
        pturning->bike_turn_start = time;
        double elapsed_time = time - pturning->camera_turn_start;
        if (elapsed_time < CameraTurnTime) {
            // If camera is mid-turn, we adjust camera start time so it seamlessly continues from the mid-turn position
            pturning->camera_turn_start = time + elapsed_time - CameraTurnTime;
        } else {
            // Set current time as camera turn time
            pturning->camera_turn_start = time;
        }
        pturning->flipped = flipped;
        if (prec) {
            // Sound if not replay
            start_wav(WAV_TURN, 0.99);
            prec->store_event(time, WAV_TURN, 0.99, -1);
        }
    }
    // Update turn position of bike
    pturning->bike_turn_position = (time - pturning->bike_turn_start) / BikeTurnTime;
#ifdef TEST
    if (pturning->bike_turn_position < 0.0) {
        internal_error("bike_turn_position < 0.0!");
    }
#endif
    if (pturning->bike_turn_position > 1.0) {
        pturning->bike_turn_position = 1.0;
    }

    // Update camera position
    pturning->camera_turn_position = update_camera_position(time - pturning->camera_turn_start, flipped);
}

// "External" physics calculation of bike
static void physics_frame_end(motorst* pmot, player_keys* pkeys, bike_metadata* pmetadata, recorder* prec,
                              hud_visibility* phud, double time, bool* pother_player_visibility, bool dead) {
    // Update visiblity of minimap/timer
    update_view_settings(pkeys, pmetadata, &phud->game_minimap, &phud->game_time, pother_player_visibility);
    if (!dead) {
        // If not dead, check for bike turn
        if (!pmetadata->turn_key_previous && is_key_down(pkeys->turn)) {
            pmot->flipped_bike = !pmot->flipped_bike;
            // Immediately update head position (but don't check collision just yet)
            set_head_position(pmot);
        }
        pmetadata->turn_key_previous = is_key_down(pkeys->turn);
    }
    // Calculate bike/camera turn position
    update_turning_data(&pmetadata->bike_flipped_data, prec, time, pmot->flipped_bike);

    // Invert camera if gravity up
    if (pmot->gravity_direction == 0) {
        pmot->flipped_gravity = !pmot->flipped_bike;
    } else {
        pmot->flipped_gravity = pmot->flipped_bike;
    }
    update_turning_data(&pmetadata->gravity_flipped_data, nullptr, time, pmot->flipped_gravity);

    // Calculate arm position
    pmetadata->arm_position = 1.0 - (time - pmetadata->volt_start_time) / VoltDelay;
    if (pmetadata->arm_position < 0.0) {
        pmetadata->arm_position = 0.0;
    }
}

// Main game loop. return finish time or -1 if dead
int game_loop(const char* filename) {
    // Initialize
    WhoDiedFirst = 1;
    Player1GotFlower = false;
    Single = State->single;
    FlagTag = State->flag_tag;
    Prec1->set_flagtag(FlagTag);
    Prec2->set_flagtag(FlagTag);
    load_best_time(filename, Single);
    Multirec = !Single;

    bool change_palette = true;
    init_physics_data();

    if (!Ptop) {
        internal_error("game_loop !Ptop!");
    }
    Ptop->flip_objects();
    Ptop->sort_objects();

    AppleCount = Ptop->activate_objects(Pmot1);
    Ptop->activate_objects(Pmot2);

    ScreenRedrawCounter = ScreenRedrawCounterInitial;

    double time = 0;
    reset_event_buffer();
    int prev_increase_screen_size = 0;
    int prev_decrease_screen_size = 0;
    int prev_snap = 0;

    stopwatch_reset();

    bike_metadata metadata1;
    bike_metadata metadata2;
    memset(&metadata1, 0, sizeof(metadata1));
    memset(&metadata2, 0, sizeof(metadata2));

    metadata2.bike_flipped_data.camera_turn_start = -1000;
    metadata1.bike_flipped_data.camera_turn_start = -1000;
    metadata2.bike_flipped_data.bike_turn_start = -1000;
    metadata1.bike_flipped_data.bike_turn_start = -1000;
    metadata2.gravity_flipped_data.camera_turn_start = -1000;
    metadata1.gravity_flipped_data.camera_turn_start = -1000;
    metadata2.gravity_flipped_data.bike_turn_start = -1000;
    metadata1.gravity_flipped_data.bike_turn_start = -1000;
    metadata2.volt_start_time = -100;
    metadata1.volt_start_time = -100;
    metadata2.player_visibility = 1;
    metadata1.player_visibility = 1;

    bool dead1 = false;
    bool dead2 = false;

    int finishtime1 = 0;
    int finishtime2 = 0;

    reset_motor_forces(Pmot1);
    reset_motor_forces(Pmot2);

    sound_init();
    Mute = false;
    if (Single) {
        start_motor_sound(true);
    } else {
        start_motor_sound(true);
        start_motor_sound(false);
    }

    flagtag_reset();

    bool both_bikes_alive = true;

    Pmot2->apple_count = 0;
    Pmot1->apple_count = 0;
    while (true) {
        // Get timestep
        double stopwatch_time = stopwatch_get();
        double target_time = stopwatch_time * 0.0024;
        if (target_time < 0.000001) {
            target_time = 0.000001;
        }
        mv_check();
        int physics_frames = 1;
        while (time <= target_time - 0.000001) {
            if (physics_frames++ % 10 == 0) {
                AppMixIntoPrimaryBuffer();
            }
            // Cap slowest frame to 0.0055 (approximately 12.6 milliseconds or 79.4 fps)
            double dt = 0.0055;
            if (time + dt > target_time) {
                dt = target_time - time;
            }
            // Bike physics
            if (!dead1) {
                physics_subframe(Pmot1, &State->keys1, &metadata1, Prec1, &finishtime1, &dead1, time, dt);
            }
            if (!Single && !dead2) {
                physics_subframe(Pmot2, &State->keys2, &metadata2, Prec2, &finishtime2, &dead2, time, dt);
            }
            // Who died first
            if (dead1 && !dead2) {
                WhoDiedFirst = 1;
            }
            if (!dead1 && dead2) {
                WhoDiedFirst = 2;
            }
            // Disable bike sounds
            if (!Single) {
                if (both_bikes_alive) {
                    if (dead1 || dead2) {
                        if (dead1) {
                            stop_motor_sound(true);
                        } else {
                            stop_motor_sound(false);
                        }
                        both_bikes_alive = false;
                    }
                }
            }
            // Finish
            if ((Single && (finishtime1 || dead1)) || (!Single && (finishtime1 || finishtime2 || (dead1 && dead2)))) {
                int finishtime = finishtime1;
                if (finishtime2) {
                    finishtime = finishtime2;
                }
                if (!dead1 || !dead2 || Single) {
                    WhoDiedFirst = 0;
                }
                Player1GotFlower = finishtime1 != 0;

                set_motor_frequency(true, 1.0, false);
                set_motor_frequency(false, 1.0, false);
                if (finishtime) {
                    // Flower sound
                    start_wav(WAV_WIN, 0.999);
                } else {
                    // Killer sound
                    start_wav(WAV_DEAD, 0.999);
                }
                freeze_os((int)(LevelEndDelay * 1000.0));
                stop_motor_sound(true);
                stop_motor_sound(false);
                Mute = true;
                nullazhangot();

                if (finishtime) {
                    Ptop->unflip_objects();
                    encode_framecount(Prec1);
                    encode_framecount(Prec2);
                    return finishtime;
                } else {
                    Ptop->unflip_objects();
                    encode_framecount(Prec1);
                    encode_framecount(Prec2);
                    return -1;
                }
            }
            time += dt;
        }

        // Flag tag
        if (!Single && FlagTag) {
            flagtag(time);
        }

        // Update sound
        if (Single) {
            set_friction_volume(metadata1.sound.friction_volume);
            set_motor_frequency(true, metadata1.sound.motor_frequency, metadata1.sound.gas);
        } else {
            set_friction_volume(metadata1.sound.friction_volume + metadata2.sound.friction_volume);
            set_motor_frequency(true, metadata1.sound.motor_frequency, metadata1.sound.gas);
            set_motor_frequency(false, metadata2.sound.motor_frequency, metadata2.sound.gas);
        }

        // Bike physics part 2 (turn, camera, arm position)
        physics_frame_end(Pmot1, &State->keys1, &metadata1, Prec1, &HudVisibility1, time, &metadata2.player_visibility,
                          dead1);
        if (!Single) {
            physics_frame_end(Pmot2, &State->keys2, &metadata2, Prec2, &HudVisibility2, time,
                              &metadata1.player_visibility, dead2);
        }

        // Render
        render_game(time, &metadata1, &metadata2, HudVisibility1.game_minimap, HudVisibility1.game_time,
                    HudVisibility2.game_minimap, HudVisibility2.game_time);

        // Set palette on first frame
        if (change_palette) {
            change_palette = false;
            Plgr->dd_palette->set();
        }

        // Universal controls
        if (!prev_increase_screen_size && is_key_down(State->key_increase_screen_size)) {
            increase_screen_size();
        }
        prev_increase_screen_size = is_key_down(State->key_increase_screen_size);
        if (!prev_decrease_screen_size && is_key_down(State->key_decrease_screen_size)) {
            decrease_screen_size();
        }
        prev_decrease_screen_size = is_key_down(State->key_decrease_screen_size);
        if (!prev_snap && is_key_down(State->key_snapshot)) {
            ScreenshotRequested = true;
        }
        prev_snap = is_key_down(State->key_snapshot); // TODO oops this line is deleted by Hib or mila

        // Esc
        if (is_key_down(DIK_ESCAPE)) {
            WhoDiedFirst = 0;

            stop_motor_sound(true);
            stop_motor_sound(false);
            Mute = true;
            nullazhangot();

            Ptop->unflip_objects();
            encode_framecount(Prec1);
            encode_framecount(Prec2);
            return -1;
        }
    }
}

// Load replay data (instead of simulating bike physics)
static bool replay_frame(motorst* pmot, player_keys* pkeys, bike_metadata* pmetadata, recorder* prec, double time,
                         hud_visibility* phud, bool* pother_player_visibility) {
    // timer/minimap visiblity
    update_view_settings(pkeys, pmetadata, &phud->replay_minimap, &phud->replay_time, pother_player_visibility);

    // Load replay data
    bool alive = prec->recall_frame(pmot, time, &pmetadata->sound);

    // Update head position
    set_head_position(pmot);

    // Load all events
    char wav_id;
    double volume;
    int object_id;
    while (prec->recall_event(time, &wav_id, &volume, &object_id)) {
        if (object_id >= 0) {
            // Eat apples
            int dummy = 0;
            handle_object_interaction(object_id, &dummy, pmot);
        } else {
            // Play sound
            start_wav((WavEventId)wav_id, volume);
            // Show volt movement
            if (wav_id == WAV_RIGHT_VOLT) {
                pmetadata->is_right_volt = true;
                pmetadata->volt_start_time = time;
            }
            if (wav_id == WAV_LEFT_VOLT) {
                pmetadata->is_right_volt = false;
                pmetadata->volt_start_time = time;
            }
        }
    }

    // Update camera position
    update_turning_data(&pmetadata->bike_flipped_data, nullptr, time, pmot->flipped_bike);

    if (pmot->gravity_direction == 0) {
        pmot->flipped_gravity = !pmot->flipped_bike;
    } else {
        pmot->flipped_gravity = pmot->flipped_bike;
    }
    update_turning_data(&pmetadata->gravity_flipped_data, nullptr, time, pmot->flipped_gravity);

    // Update arm position
    pmetadata->arm_position = 1.0 - (time - pmetadata->volt_start_time) / VoltDelay;
    if (pmetadata->arm_position < 0.0) {
        pmetadata->arm_position = 0.0;
    }

    return alive;
}

// Main game loop for replays
int replay_loop(const char* filename, bool restore_player_visibility) {
    Single = !Multirec;
    FlagTag = Prec1->get_flagtag();
    load_best_time(filename, Single);

    bool change_palette = true;
    init_physics_data();

    if (!Ptop) {
        internal_error("replay_loop !Ptop!");
    }
    Ptop->flip_objects();
    Ptop->sort_objects();

    AppleCount = Ptop->activate_objects(Pmot1);
    Ptop->activate_objects(Pmot2);

    ScreenRedrawCounter = ScreenRedrawCounterInitial;
    reset_event_buffer();

    stopwatch_reset();

    int prev_increase_screen_size = 0;
    int prev_decrease_screen_size = 0;
    int prev_snap = 0;

    bike_metadata metadata1;
    bike_metadata metadata2;
    memset(&metadata1, 0, sizeof(metadata1));
    memset(&metadata2, 0, sizeof(metadata2));

    metadata2.bike_flipped_data.camera_turn_start = -1000;
    metadata1.bike_flipped_data.camera_turn_start = -1000;
    metadata2.bike_flipped_data.bike_turn_start = -1000;
    metadata1.bike_flipped_data.bike_turn_start = -1000;
    metadata2.gravity_flipped_data.camera_turn_start = -1000;
    metadata1.gravity_flipped_data.camera_turn_start = -1000;
    metadata2.gravity_flipped_data.bike_turn_start = -1000;
    metadata1.gravity_flipped_data.bike_turn_start = -1000;
    metadata2.volt_start_time = -100;
    metadata1.volt_start_time = -100;

    if (restore_player_visibility) {
        metadata1.player_visibility = PreviousPlayer1Visiblity;
        metadata2.player_visibility = PreviousPlayer2Visibility;
    } else {
        metadata1.player_visibility = 1;
        metadata2.player_visibility = 1;
    }

    reset_motor_forces(Pmot1);
    reset_motor_forces(Pmot2);

    sound_init();
    Mute = false;
    if (Single) {
        start_motor_sound(true);
    } else {
        start_motor_sound(true);
        start_motor_sound(false);
    }

    flagtag_reset();

    bool alive1 = true;
    bool alive2 = true;
    while (true) {
        // Get timestep
        mv_check();
        double target_time = stopwatch_get() * 0.0024;
        // Simulate bikes
        bool dead1 = !replay_frame(Pmot1, &State->keys1, &metadata1, Prec1, target_time, &HudVisibility1,
                                   &metadata2.player_visibility);
        bool dead2 = false;
        if (!Single) {
            dead2 = !replay_frame(Pmot2, &State->keys2, &metadata2, Prec2, target_time, &HudVisibility2,
                                  &metadata1.player_visibility);
        }
        if (!((Single && dead1) || (!Single && dead1 && dead2))) {
            // Not the end of the replay
            if (!Single) {
                // Turn off the sound of a dead or finished bike
                if (alive1 && dead1) {
                    stop_motor_sound(true);
                    alive1 = false;
                }
                if (alive2 && dead2) {
                    stop_motor_sound(false);
                    alive2 = false;
                }
                flagtag_replay(target_time);
            }
            // Update sound
            if (Single) {
                set_motor_frequency(true, metadata1.sound.motor_frequency, metadata1.sound.gas);
                set_friction_volume(metadata1.sound.friction_volume);
            } else {
                set_motor_frequency(true, metadata1.sound.motor_frequency, metadata1.sound.gas);
                set_motor_frequency(false, metadata2.sound.motor_frequency, metadata2.sound.gas);
                set_friction_volume(metadata1.sound.friction_volume + metadata2.sound.friction_volume);
            }

            // Render
            render_game(target_time, &metadata1, &metadata2, HudVisibility1.replay_minimap, HudVisibility1.replay_time,
                        HudVisibility2.replay_minimap, HudVisibility2.replay_time);

            // Update palette on first frame
            if (change_palette) {
                change_palette = false;
                Plgr->dd_palette->set();
            }

            // Universal controls
            if (!prev_increase_screen_size && is_key_down(State->key_increase_screen_size)) {
                increase_screen_size();
            }
            prev_increase_screen_size = is_key_down(State->key_increase_screen_size);
            if (!prev_decrease_screen_size && is_key_down(State->key_decrease_screen_size)) {
                decrease_screen_size();
            }
            prev_decrease_screen_size = is_key_down(State->key_decrease_screen_size);
            if (!prev_snap && is_key_down(State->key_snapshot)) {
                ScreenshotRequested = true;
            }
            prev_snap = is_key_down(State->key_snapshot);

        } else {
            // End of replay
            set_motor_frequency(true, 1.0, false);
            set_motor_frequency(false, 1.0, false);
            stop_motor_sound(true);
            stop_motor_sound(false);
            set_friction_volume(0.0);

            freeze_os((int)(LevelEndDelay * 400));
            Mute = true;
            nullazhangot();

            Ptop->unflip_objects();

            // Remember player 1 and player 2 visibility
            PreviousPlayer1Visiblity = metadata1.player_visibility;
            PreviousPlayer2Visibility = metadata2.player_visibility;
            return 0;
        }

        // Esc
        if (is_key_down(DIK_ESCAPE)) {
            set_motor_frequency(true, 1.0, false);
            set_motor_frequency(false, 1.0, false);
            stop_motor_sound(true);
            stop_motor_sound(false);
            set_friction_volume(0.0);

            freeze_os((int)(LevelEndDelay * 400));
            Mute = true;
            nullazhangot();

            Ptop->unflip_objects();

            // Remember player 1 and player 2 visibility
            PreviousPlayer1Visiblity = metadata1.player_visibility;
            PreviousPlayer2Visibility = metadata2.player_visibility;
            return -1;
        }
    }
}