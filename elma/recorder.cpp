#include "qopen.h"
#include "adatok.h"
#include "fogocska.h"
#include "kozos.h"
#include "recorder.h"
#include "w_v.h"
#include "all.h"

#define RECORDER_MAGIC_NUMBER 4796277

#define MAX_FRAMES (60 * 5 * 30 - 19)
#define MAX_EVENTS (3900)

static const double RecorderFrameRate = RECORDER_FRAMERATE;
static const double TimeRatio = RecorderFrameRate / (182.0 * 0.0024);
static const double TimeRatioInverse = 1.0 / TimeRatio;

int Multirec = 0;

recorder* Prec1;
recorder* Prec2;

recorder::recorder() {
    levelname[0] = 0;
    bike_x = nullptr;
    bike_y = nullptr;
    left_wheel_x = nullptr;
    left_wheel_y = nullptr;
    right_wheel_x = nullptr;
    right_wheel_y = nullptr;
    body_x = nullptr;
    body_y = nullptr;
    left_wheel_rotation = nullptr;
    bike_rotation = nullptr;
    right_wheel_rotation = nullptr;
    motor_frequency = nullptr;
    friction_volume = nullptr;
    flags = nullptr;
    events = nullptr;

    framecount = 0;
    eventcount = 0;
    flagtag = 0;

    bike_x = new float[MAX_FRAMES];
    bike_y = new float[MAX_FRAMES];
    left_wheel_x = new short[MAX_FRAMES];
    left_wheel_y = new short[MAX_FRAMES];
    right_wheel_x = new short[MAX_FRAMES];
    right_wheel_y = new short[MAX_FRAMES];
    body_x = new short[MAX_FRAMES];
    body_y = new short[MAX_FRAMES];
    left_wheel_rotation = new unsigned char[MAX_FRAMES];
    bike_rotation = new short[MAX_FRAMES];
    right_wheel_rotation = new unsigned char[MAX_FRAMES];
    motor_frequency = new unsigned char[MAX_FRAMES];
    friction_volume = new unsigned char[MAX_FRAMES];
    flags = new unsigned char[MAX_FRAMES];
    events = new event[MAX_EVENTS];

    if (!bike_x || !bike_y || !left_wheel_x || !left_wheel_y || !right_wheel_x || !right_wheel_y || !body_x ||
        !body_y || !left_wheel_rotation || !bike_rotation || !right_wheel_rotation || !motor_frequency || !flags ||
        !events || !friction_volume) {
        external_error("memory");
    }
}

recorder::~recorder() { internal_error("sunl: not implemented!"); }

void recorder::erase(char* levelname_p) {
    if (strlen(levelname_p) > 12) {
        internal_error("recorder::erase strlen");
    }
    strcpy(levelname, levelname_p);
    framecount = 0;
    eventcount = 0;
    end = 0;
    current_event_index = 0;
    next_frame_index = 0;
}

void recorder::rewind() {
    end = 0;
    current_event_index = 0;
    next_frame_index = 0;
}

int recorder::get_flagtag() { return flagtag; }

void recorder::set_flagtag(int flagtag_p) { flagtag = flagtag_p; }

static const double PositionRatio = 1000.0;
static const double PositionRatioInverse = 1.0 / PositionRatio;
static const double WheelRotationRatio = 250.0 / (Pi + Pi);
static const double WheelRotationRatioInverse = 1.0 / WheelRotationRatio;
static const double BikeRotationRatio = 10000.0 / (Pi + Pi);
static const double BikeRotationRatioInverse = 1.0 / BikeRotationRatio;
static const double MotorFrequencyRatio = 250.0;
static const double MotorFrequencyRatioInverse = 1.0 / MotorFrequencyRatio;
static const double FrictionVolumeRatio = 125.0;
static const double FrictionVolumeRatioInverse = 1.0 / MotorFrequencyRatio;

bool recorder::recall_frame(motorst* pmot, double time, bike_sound* pbs) {
    if (framecount <= 0) {
        internal_error("recall_frame framecount <= 0!");
    }

    int index1 = (int)(TimeRatio * time);
    double index2_weight = TimeRatio * time - index1;
    if (index2_weight < 0.0) {
        index2_weight = 0.0;
    }
    if (index2_weight > 1.0) {
        index2_weight = 1.0;
    }
    int index2 = index1 + 1;
    double index1_weight = 1.0 - index2_weight;
    if (index1 < 0) {
        index1 = 0;
    }
    if (index2 < 0) {
        index2 = 0;
    }

    if (end) {
        pbs->motor_frequency = 1.0;
        pbs->gas = 0;
        pbs->friction_volume = 0.0;
        return 0;
    }
    if (index1 >= framecount - 1) {
        index1 = framecount - 1;
        end = 1;
    }
    if (index2 >= framecount - 1) {
        index2 = framecount - 1;
    }

    // OBJDIFF minor: floating point stack order
    pmot->bike.r.x = index2_weight * bike_x[index2] + index1_weight * bike_x[index1];
    pmot->bike.r.y = index2_weight * bike_y[index2] + index1_weight * bike_y[index1];
    pmot->left_wheel.r.x =
        (index2_weight * left_wheel_x[index2] + index1_weight * left_wheel_x[index1]) * PositionRatioInverse +
        pmot->bike.r.x;
    pmot->left_wheel.r.y =
        (index2_weight * left_wheel_y[index2] + index1_weight * left_wheel_y[index1]) * PositionRatioInverse +
        pmot->bike.r.y;
    pmot->right_wheel.r.x =
        (index2_weight * right_wheel_x[index2] + index1_weight * right_wheel_x[index1]) * PositionRatioInverse +
        pmot->bike.r.x;
    pmot->right_wheel.r.y =
        (index2_weight * right_wheel_y[index2] + index1_weight * right_wheel_y[index1]) * PositionRatioInverse +
        pmot->bike.r.y;
    pmot->body_r.x =
        (index2_weight * body_x[index2] + index1_weight * body_x[index1]) * PositionRatioInverse + pmot->bike.r.x;
    pmot->body_r.y =
        (index2_weight * body_y[index2] + index1_weight * body_y[index1]) * PositionRatioInverse + pmot->bike.r.y;

    if (index1 >= 2) {
        if (abs(bike_rotation[index1] - bike_rotation[index2]) > 9000) {
            if (bike_rotation[index1] > bike_rotation[index2]) {
                pmot->bike.rotation =
                    (index1_weight * (bike_rotation[index1] - 10000) + index2_weight * bike_rotation[index2]) *
                    BikeRotationRatioInverse;
            } else {
                // TODO bug we multiply index1_weight twice, causing bike jitters
                pmot->bike.rotation = (index1_weight * index1_weight * bike_rotation[index1] +
                                       index2_weight * (bike_rotation[index2] - 10000)) *
                                      BikeRotationRatioInverse;
            }
        } else {
            pmot->bike.rotation = (index1_weight * bike_rotation[index1] + index2_weight * bike_rotation[index2]) *
                                  BikeRotationRatioInverse;
        }

        if (abs(left_wheel_rotation[index1] - left_wheel_rotation[index2]) > 220) {
            if (left_wheel_rotation[index1] > left_wheel_rotation[index2]) {
                pmot->left_wheel.rotation = (index1_weight * (left_wheel_rotation[index1] - 250) +
                                             index2_weight * left_wheel_rotation[index2]) *
                                            WheelRotationRatioInverse;
            } else {
                // TODO bug we multiply index1_weight twice, causing bike jitters
                pmot->left_wheel.rotation = (index1_weight * index1_weight * left_wheel_rotation[index1] +
                                             index2_weight * (left_wheel_rotation[index2] - 250)) *
                                            WheelRotationRatioInverse;
            }
        } else {
            pmot->left_wheel.rotation =
                (index1_weight * left_wheel_rotation[index1] + index2_weight * left_wheel_rotation[index2]) *
                WheelRotationRatioInverse;
        }

        if (abs(right_wheel_rotation[index1] - right_wheel_rotation[index2]) > 220) {
            if (right_wheel_rotation[index1] > right_wheel_rotation[index2]) {
                pmot->right_wheel.rotation = (index1_weight * (right_wheel_rotation[index1] - 250) +
                                              index2_weight * right_wheel_rotation[index2]) *
                                             WheelRotationRatioInverse;
            } else {
                // TODO bug we multiply index1_weight twice, causing bike jitters
                pmot->right_wheel.rotation = (index1_weight * index1_weight * right_wheel_rotation[index1] +
                                              index2_weight * (right_wheel_rotation[index2] - 250)) *
                                             WheelRotationRatioInverse;
            }
        } else {
            pmot->right_wheel.rotation =
                (index1_weight * right_wheel_rotation[index1] + index2_weight * right_wheel_rotation[index2]) *
                WheelRotationRatioInverse;
        }

    } else {
        // TODO - this just makes the beginning of replays janky(?)
        pmot->bike.rotation = bike_rotation[index2] * BikeRotationRatioInverse;
        pmot->left_wheel.rotation = left_wheel_rotation[index2] * WheelRotationRatioInverse;
        pmot->right_wheel.rotation = right_wheel_rotation[index2] * WheelRotationRatioInverse;
    }

    pbs->gas = (flags[index1] >> 0) & 1;
    pmot->flipped_bike = (flags[index1] >> 1) & 1;
    FlagTagAHasFlag = (flags[index1] >> 2) & 1;
    FlagTagImmunity = (flags[index1] >> 3) & 1;
    pbs->motor_frequency = 1.0 + MotorFrequencyRatioInverse * motor_frequency[index1];
    pbs->friction_volume = FrictionVolumeRatioInverse * friction_volume[index1];
    return 1;
}

void recorder::store_frames(motorst* pmot, double time, bike_sound* pbs) {
    // OBJDIFF: minor - stack isn't perfect
    if (next_frame_index == 0) {
        previous_bike_r = pmot->bike.r;
        previous_time = -1E-11;
        next_time = 0.0;
    }
    if (time < next_time) {
        previous_bike_r = pmot->bike.r;
        previous_time = time;
        return;
    }
    while (true) {
        // Interpolate bike position but not wheel/head positions, leading to jitters at low fps
        vect2 interpolated_r =
            (pmot->bike.r - previous_bike_r) * ((next_time - previous_time) / (time - previous_time)) + previous_bike_r;
        int index = next_frame_index;
        if (index >= MAX_FRAMES) {
            return;
        }
        bike_x[index] = (float)(interpolated_r.x);
        bike_y[index] = (float)(interpolated_r.y);
        left_wheel_x[index] = (short)((pmot->left_wheel.r.x - pmot->bike.r.x) * PositionRatio);
        left_wheel_y[index] = (short)((pmot->left_wheel.r.y - pmot->bike.r.y) * PositionRatio);
        right_wheel_x[index] = (short)((pmot->right_wheel.r.x - pmot->bike.r.x) * PositionRatio);
        right_wheel_y[index] = (short)((pmot->right_wheel.r.y - pmot->bike.r.y) * PositionRatio);
        body_x[index] = (short)((pmot->body_r.x - pmot->bike.r.x) * PositionRatio);
        body_y[index] = (short)((pmot->body_r.y - pmot->bike.r.y) * PositionRatio);

        double rotation = pmot->bike.rotation;
        while (rotation <= 0.0) {
            rotation += TwoPi;
        }
        while (rotation > TwoPi) {
            rotation -= TwoPi;
        }
        bike_rotation[index] = (short)(rotation * BikeRotationRatio);

        // TODO bug this calculation is doesn't work properly with a brake-stretch, causing a very slight desync
        if (pmot->left_wheel.rotation <= 0.0) {
            left_wheel_rotation[index] = (unsigned char)((TwoPi + pmot->left_wheel.rotation) * WheelRotationRatio);
        } else {
            left_wheel_rotation[index] = (unsigned char)(pmot->left_wheel.rotation * WheelRotationRatio);
        }
        // TODO bug this calculation is doesn't work properly with a brake-stretch, causing a very slight desync
        if (pmot->right_wheel.rotation <= 0.0) {
            right_wheel_rotation[index] = (unsigned char)((TwoPi + pmot->right_wheel.rotation) * WheelRotationRatio);
        } else {
            right_wheel_rotation[index] = (unsigned char)(pmot->right_wheel.rotation * WheelRotationRatio);
        }

        memcpy(&flags[index], &interpolated_r.y, 1);
        flags[index] &= 0xF0;
        if (pbs->gas) {
            flags[index] += 1 << 0;
        }
        if (pmot->flipped_bike) {
            flags[index] += 1 << 1;
        }
        if (FlagTagAHasFlag) {
            flags[index] += 1 << 2;
        }
        if (FlagTagImmunity) {
            flags[index] += 1 << 3;
        }

        if (pbs->motor_frequency < 1.0) {
            pbs->motor_frequency = 1.0;
        }

        motor_frequency[index] = (unsigned char)((pbs->motor_frequency - 1.0) * MotorFrequencyRatio);
        friction_volume[index] = (unsigned char)(pbs->friction_volume * FrictionVolumeRatio);

        next_frame_index = next_frame_index + 1;
        next_time += TimeRatioInverse;

        if (time < next_time) {
            previous_bike_r = pmot->bike.r;
            previous_time = time;
            framecount = next_frame_index;
            return;
        }
    }
}

// Store event
void recorder::store_event(double time, char wav_id, double volume, int object_id) {
    if (eventcount >= MAX_EVENTS) {
        return;
    }
    if (eventcount > 0) {
        if (events[unsigned(eventcount - 1)].time > time + 0.00001) {
            char tmp[50];
            double time2 = events[unsigned(eventcount - 1)].time;
            sprintf(tmp, "t1: negative time: %f\n", float(time - time2));
            internal_error(tmp);
        }
    }
    events[unsigned(eventcount)].time = time;
    events[unsigned(eventcount)].wav_id = wav_id;
    events[unsigned(eventcount)].volume = (float)(volume);
    events[unsigned(eventcount)].object_id = (short)(object_id);
    eventcount++;
}

// Get next event if it is time
bool recorder::recall_event(double time, char* pwav_id, double* pvolume, int* pobject_id) {
    if (current_event_index < eventcount) {
        if (events[unsigned(current_event_index)].time <= time) {
            *pwav_id = events[unsigned(current_event_index)].wav_id;
            *pvolume = events[unsigned(current_event_index)].volume;
            *pobject_id = events[unsigned(current_event_index)].object_id;
            current_event_index++;
            return true;
        }
    }
    return false;
}

static void load_error(const char* filename) { internal_error("Failed to read rec file!: ", filename); }

int recorder::load(const char* filename, FILE* h, bool demo) {
    bool keep_file = false;
    if (h) {
        keep_file = true;
    } else {
        if (demo) {
            h = qopen(filename, "rb");
            if (!h) {
                internal_error("Failed to open demo file!: ", filename);
            }
        } else {
            char tmp[40];
            sprintf(tmp, "rec\\%s", filename);
            h = fopen(tmp, "rb");
            if (!h) {
                external_error("Could not open for reading record file!:", tmp);
            }
        }
    }

    framecount = 0;
    if (fread(&framecount, 1, 4, h) != 4) {
        load_error(filename);
    }
    if (framecount <= 0) {
        internal_error("recorder load framecount <= 0!: ", filename);
    }
    if (framecount > MAX_FRAMES) {
        internal_error("recorder load framecount > MAX_FRAMES!");
    }

    int version = 0;
    if (fread(&version, 1, 4, h) != 4) {
        load_error(filename);
    }
    if (version < 131) {
        external_error("Recorded file version is too old!", filename);
    }
    if (version > 131) {
        external_error("Recorded file version is too new!", filename);
    }

    int multirec = 0;
    if (fread(&multirec, 1, 4, h) != 4) {
        load_error(filename);
    }
    if (fread(&flagtag, 1, 4, h) != 4) {
        load_error(filename);
    }

    int level_id = 0;
    if (fread(&level_id, 1, 4, h) != 4) {
        load_error(filename);
    }
    if (fread(levelname, 1, sizeof(levelname), h) != sizeof(levelname)) {
        load_error(filename);
    }

    unsigned int float_length = framecount * sizeof(float);
    unsigned int short_length = framecount * sizeof(short);
    unsigned int char_length = framecount * sizeof(char);
    if (fread(bike_x, 1, float_length, h) != float_length) {
        load_error(filename);
    }
    if (fread(bike_y, 1, float_length, h) != float_length) {
        load_error(filename);
    }
    if (fread(left_wheel_x, 1, short_length, h) != short_length) {
        load_error(filename);
    }
    if (fread(left_wheel_y, 1, short_length, h) != short_length) {
        load_error(filename);
    }
    if (fread(right_wheel_x, 1, short_length, h) != short_length) {
        load_error(filename);
    }
    if (fread(right_wheel_y, 1, short_length, h) != short_length) {
        load_error(filename);
    }
    if (fread(body_x, 1, short_length, h) != short_length) {
        load_error(filename);
    }
    if (fread(body_y, 1, short_length, h) != short_length) {
        load_error(filename);
    }
    if (fread(bike_rotation, 1, short_length, h) != short_length) {
        load_error(filename);
    }
    if (fread(left_wheel_rotation, 1, char_length, h) != char_length) {
        load_error(filename);
    }
    if (fread(right_wheel_rotation, 1, char_length, h) != char_length) {
        load_error(filename);
    }
    if (fread(flags, 1, char_length, h) != char_length) {
        load_error(filename);
    }
    if (fread(motor_frequency, 1, char_length, h) != char_length) {
        load_error(filename);
    }
    if (fread(friction_volume, 1, char_length, h) != char_length) {
        load_error(filename);
    }

    if (fread(&eventcount, 1, 4, h) != 4) {
        load_error(filename);
    }
    if (eventcount < 0) {
        internal_error("eventcount < 0!");
    }
    if (eventcount > MAX_EVENTS) {
        internal_error("rec load eventcount > MAX_EVENTS!");
    }
    unsigned int event_length = eventcount * sizeof(event);
    if (fread(events, 1, unsigned(event_length), h) != event_length) {
        load_error(filename);
    }

    int magic = 0;
    if (fread(&magic, 1, 4, h) != 4) {
        load_error(filename);
    }
    if (magic != RECORDER_MAGIC_NUMBER) {
        internal_error("magic != RECORDER_MAGIC_NUMBER");
    }

    if (!keep_file) {
        if (demo) {
            qclose(h);
        } else {
            fclose(h);
        }
    }

    return level_id;
}

static void save_error(const char* filename) { internal_error("Failed to write rec file!: ", filename); }

void recorder::save(const char* filename, FILE* h, int level_id, int flagtag_p) {
    flagtag = flagtag_p;
    bool keep_file = false;
    if (h) {
        keep_file = true;
    };

    if (framecount == 0) {
        internal_error("save framecount == 0!");
    }

    if (!h) {
        char tmp[40];
        sprintf(tmp, "rec\\%s", filename);
        h = fopen(tmp, "wb");
        if (!h) {
            external_error("Could not open for writing record file!: ", tmp);
        }
    }

    if (fwrite(&framecount, 1, 4, h) != 4) {
        save_error(filename);
    }
    int version = 131;
    if (fwrite(&version, 1, 4, h) != 4) {
        save_error(filename);
    }
    if (fwrite(&Multirec, 1, 4, h) != 4) {
        save_error(filename);
    }
    if (fwrite(&flagtag, 1, 4, h) != 4) {
        save_error(filename);
    }
    if (fwrite(&level_id, 1, 4, h) != 4) {
        save_error(filename);
    }
    if (fwrite(&levelname, 1, sizeof(levelname), h) != sizeof(levelname)) {
        save_error(filename);
    }

    unsigned int float_length = framecount * sizeof(float);
    unsigned int short_length = framecount * sizeof(short);
    unsigned int char_length = framecount * sizeof(char);
    if (fwrite(bike_x, 1, float_length, h) != float_length) {
        save_error(filename);
    }
    if (fwrite(bike_y, 1, float_length, h) != float_length) {
        save_error(filename);
    }
    if (fwrite(left_wheel_x, 1, short_length, h) != short_length) {
        save_error(filename);
    }
    if (fwrite(left_wheel_y, 1, short_length, h) != short_length) {
        save_error(filename);
    }
    if (fwrite(right_wheel_x, 1, short_length, h) != short_length) {
        save_error(filename);
    }
    if (fwrite(right_wheel_y, 1, short_length, h) != short_length) {
        save_error(filename);
    }
    if (fwrite(body_x, 1, short_length, h) != short_length) {
        save_error(filename);
    }
    if (fwrite(body_y, 1, short_length, h) != short_length) {
        save_error(filename);
    }
    if (fwrite(bike_rotation, 1, short_length, h) != short_length) {
        save_error(filename);
    }
    if (fwrite(left_wheel_rotation, 1, char_length, h) != char_length) {
        save_error(filename);
    }
    if (fwrite(right_wheel_rotation, 1, char_length, h) != char_length) {
        save_error(filename);
    }
    if (fwrite(flags, 1, char_length, h) != char_length) {
        save_error(filename);
    }
    if (fwrite(motor_frequency, 1, char_length, h) != char_length) {
        save_error(filename);
    }
    if (fwrite(friction_volume, 1, char_length, h) != char_length) {
        save_error(filename);
    }

    if (fwrite(&eventcount, 1, 4, h) != 4) {
        save_error(filename);
    }
    unsigned int event_length = eventcount * sizeof(event);
    if (fwrite(events, 1, event_length, h) != event_length) {
        save_error(filename);
    }

    int magic = RECORDER_MAGIC_NUMBER;
    if (fwrite(&magic, 1, 4, h) != 4) {
        save_error(filename);
    }

    if (!keep_file) {
        fclose(h);
    }
}

int load_replays(const char* filename, bool demo) {
    FILE* h;
    if (demo) {
        h = qopen(filename, "rb");
        if (!h) {
            external_error("Could not open for reading record file!: !: ", filename);
        }
    } else {
        char tmp[40];
        sprintf(tmp, "rec\\%s", filename);
        h = fopen(tmp, "rb");
        if (!h) {
            external_error("Could not open for reading record file!:", tmp);
        }
    }

    int framecount = 0;
    if (fread(&framecount, 1, 4, h) != 4) {
        load_error(filename);
    }
    int version = 0;
    if (fread(&version, 1, 4, h) != 4) {
        load_error(filename);
    }
    if (version < 131) {
        external_error("Recorded file version is too old!", filename);
    }
    if (version > 131) {
        external_error("Recorded file version is too new!", filename);
    }

    if (fread(&Multirec, 1, 4, h) != 4) {
        load_error(filename);
    }

    if (demo) {
        qclose(h);
    } else {
        fclose(h);
    }

    int level_id;
    if (Multirec) {
        if (demo) {
            h = qopen(filename, "rb");
            if (!h) {
                external_error("Could not open for reading demo record file!:", filename);
            }
        } else {
            char tmp[40];
            sprintf(tmp, "rec\\%s", filename);
            h = fopen(tmp, "rb");
            if (!h) {
                external_error("Could not open for reading record file!:", tmp);
            }
        }

        level_id = Prec1->load(filename, h, demo);
        Prec2->load(filename, h, demo);

        if (demo) {
            qclose(h);
        } else {
            fclose(h);
        }
    } else {
        level_id = Prec1->load(filename, nullptr, demo);
    }
    return level_id;
}

void save_replays(const char* filename, int level_id, int flagtag) {
    if (Multirec) {
        char tmp[40];
        sprintf(tmp, "rec\\%s", filename);
        FILE* h = fopen(tmp, "wb");
        if (!h) {
            external_error("Could not open for writing record file!: !: ", tmp);
        }
        Prec1->save(filename, h, level_id, flagtag);
        Prec2->save(filename, h, level_id, flagtag);
        fclose(h);
    } else {
        Prec1->save(filename, nullptr, level_id, flagtag);
    }
}

#define EVENT_BUFFER_MAX_LENGTH 200 // TODO we need to increase this to prevent desyncs if getting more than 200 apples

static int EventBufferLength = 0;
static WavEventId EventBufferWavId[EVENT_BUFFER_MAX_LENGTH];
static double EventBufferVolume[EVENT_BUFFER_MAX_LENGTH];
static int EventBufferObjectId[EVENT_BUFFER_MAX_LENGTH];

// Add an event to the buffer
void add_event_buffer(WavEventId wav_id, double volume, int object_id) {
    if (EventBufferLength < EVENT_BUFFER_MAX_LENGTH) {
        EventBufferWavId[EventBufferLength] = wav_id;
        EventBufferVolume[EventBufferLength] = volume;
        EventBufferObjectId[EventBufferLength] = object_id;
        EventBufferLength++;
    }
}

// Disable all events in the buffer
void reset_event_buffer() { EventBufferLength = 0; }

// Get the next event in the buffer
bool get_event_buffer(WavEventId* pwav_id, double* pvolume, int* pobject_id) {
    if (EventBufferLength == 0) {
        return false;
    }
    *pwav_id = EventBufferWavId[0];
    *pvolume = EventBufferVolume[0];
    *pobject_id = EventBufferObjectId[0];
    EventBufferLength--;
    for (int i = 0; i < EventBufferLength; i++) {
        EventBufferWavId[i] = EventBufferWavId[i + 1];
        EventBufferVolume[i] = EventBufferVolume[i + 1];
        EventBufferObjectId[i] = EventBufferObjectId[i + 1];
    }
    return true;
}
