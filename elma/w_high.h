#pragma once

enum WavEventId {
    WAV_NULL = 0,
    WAV_BUMP = 1,
    WAV_DEAD = 2,
    WAV_WIN = 3,
    WAV_FOOD = 4,
    WAV_TURN = 5,
    WAV_RIGHT_VOLT = 6,
    WAV_LEFT_VOLT = 7
};

extern bool SoundSuccessfullyInitialized;
extern bool Mute;

void wavbank_init();
void wavbank_delete(); // Unused

void start_motor_sound(bool mot1);
void stop_motor_sound(bool mot1);
void set_motor_frequency(bool mot1, double frequency, bool gas);

void set_friction_volume(double friction_volume);

void start_wav(WavEventId event_id, double volume);

void freeze_os(int milliseconds);

void CustomMixer(void* lpvPtr1, int dwBytes1, void* lpvPtr2, int dwBytes2, int use_16bit_audio);