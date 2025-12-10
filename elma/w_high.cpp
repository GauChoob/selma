#include "w_high.h"
#include "h_wav.h"
#include "state.h"
#include "w_v.h"
#include "all.h"

enum MotorState {
    MOTOR_START = 0,
    MOTOR_IDLE = 1,
    MOTOR_IDLE_TO_GAS_START_TRANSITION = 2,
    MOTOR_GAS_START = 3,
    MOTOR_GASSING = 4
};

struct motor_sound {
    bool enabled;                 // true if bike sound enabled
    double previous_frequency;    // Bike frequency previous
    double next_frequency;        // Bike frequency next
    bool gas;                     // 1 if the player is gassing
    MotorState motor_state;       // Which bike sound effect to play
    int playback_index_start;     // Playback sample index of wav8 Pw1
    int playback_index_idle;      // Playback sample index of wav8 Pw2
    int playback_index_gas_start; // Playback sample index of wav8 Pw3
};

static motor_sound MotorSound1;
static motor_sound MotorSound2;

#define WAVBANK_MAX_LENGTH 20
wav* WavBank[WAVBANK_MAX_LENGTH];

static const int FadeLength = 100;
static const int HarlMaxIndex1 = 7526;
static const int HarlMaxIndex2 = 34648;
static const int HarlMaxIndex3 = 38766;
static const int Harl2MinIndex = 14490;
static const int Harl2MaxIndex = 18906;
static const double FadeLengthReciprocal = 1.0 / FadeLength;

#define MAX_WAV_EVENTS (5)
static int WavEventActive[MAX_WAV_EVENTS];
static UnsignedFixedPoint WavEventVolume[MAX_WAV_EVENTS];
static int WavEventPlaybackIndex[MAX_WAV_EVENTS];
static wav* WavEventWav[MAX_WAV_EVENTS];

bool SoundSuccessfullyInitialized = false;
bool Mute = false;

static wav *Pw1 = nullptr, *Pw2 = nullptr, *Pw3 = nullptr, *Pw4 = nullptr, *Pfriction = nullptr;
static wav2* Pw42_1 = nullptr;
static wav2* Pw42_2 = nullptr;

static bool WavFilesLoaded = false;
static int ActiveWavEventCount = 0;

static double PreviousFrictionVolume = 0.0;
static double NextFrictionVolume = 0.0;

static int PfrictionIndex = 0;

// Initialize sounds
void wavbank_init() {
    if (WavFilesLoaded) {
        internal_error("WavFilesLoaded wavbank_init!");
    }
    WavFilesLoaded = true;
    if (!SoundSuccessfullyInitialized) {
        return;
    }

    Mute = true;

    // Load WavBank for sound events
    for (int i = 0; i < WAVBANK_MAX_LENGTH; i++) {
        WavBank[i] = nullptr;
    }
    WavBank[WAV_BUMP] = new wav("utodes.wav", 0.25);
    WavBank[WAV_DEAD] = new wav("torik.wav", 0.34);
    WavBank[WAV_WIN] = new wav("siker.wav", 0.8);
    WavBank[WAV_FOOD] = new wav("eves.wav", 0.5);
    WavBank[WAV_TURN] = new wav("fordul.wav", 0.3);
    WavBank[WAV_RIGHT_VOLT] = new wav("ugras.wav", 0.34);
    WavBank[WAV_LEFT_VOLT] = WavBank[WAV_RIGHT_VOLT];

    // Bike squeak sound
    Pfriction = new wav("dorzsol.wav", 0.44);
    Pfriction->loop(FadeLength);

    // Bike engine sound
    double volume = 0.26;
    // OBJDIFF: significant - asm order different
    Pw1 = new wav("harl.wav", volume, 0, HarlMaxIndex1 + FadeLength);
    Pw2 = new wav("harl.wav", volume, HarlMaxIndex1, HarlMaxIndex2);
    Pw3 = new wav("harl.wav", volume, HarlMaxIndex2 - FadeLength, HarlMaxIndex3);
    // Bike gassing sound
    Pw4 = new wav("harl2.wav", volume, Harl2MinIndex, Harl2MaxIndex);

    // Post-process bike sounds
    Pw2->loop(FadeLength);
    Pw4->loop(FadeLength);
    Pw3->fade(Pw4, FadeLength);

    // Make gas sound able to be played back at different speeds
    Pw42_1 = new wav2(Pw4);
    Pw42_1->reset();
    Pw42_2 = new wav2(Pw4);
    Pw42_2->reset();

    // Initialize wavbank playing sounds buffer
    for (int i = 0; i < MAX_WAV_EVENTS; i++) {
        WavEventActive[i] = 0;
        WavEventPlaybackIndex[i] = 0;
        WavEventVolume[i] = 0;
        WavEventWav[i] = nullptr;
    }
    Mute = false;

    // This does not exist in Across, I guess Balazs felt this wav was too loud. I dunno why he didn't adjust the
    // maxamplitude when the wav file was created above
    Pw2->volume(0.4);
}

// TODO unused, when quitting
void wavbank_delete() {
    if (!SoundSuccessfullyInitialized) {
        return;
    }
    if (!WavFilesLoaded) {
        internal_error("wavbank_delete !WavFilesLoaded!");
    }
    for (int i = 0; i < WAVBANK_MAX_LENGTH; i++) {
        if (WavBank[i]) {
            delete WavBank[i];
            WavBank[i] = nullptr;
        }
    }
}

// Set bike gas sound playback speed
void set_motor_frequency(bool mot1, double frequency, bool gas) {
    if (!SoundSuccessfullyInitialized) {
        return;
    }
    motor_sound* pmot = mot1 ? &MotorSound1 : &MotorSound2;

    pmot->gas = gas;
    if (frequency > 2.0) {
        frequency = 2.0;
    }
    if (frequency < 1.0) {
        frequency = 0.0;
    }
    pmot->next_frequency = frequency;
}

// Set bike squeak sound
void set_friction_volume(double friction_volume) {
    if (friction_volume > 1.0) {
        friction_volume = 1.0;
    }
    if (friction_volume < 0) {
        friction_volume = 0.0;
    }
    NextFrictionVolume = friction_volume;
}

// Start a wavbank event
void start_wav(WavEventId event_id, double volume) {
    if (!SoundSuccessfullyInitialized || Mute) {
        return;
    }

    if (volume <= 0.0 || volume >= 1.0) {
        internal_error("wav: volume <= 0.0 || volume >= 1.0!");
    }

    wav* pwav = WavBank[event_id];

    if (ActiveWavEventCount >= MAX_WAV_EVENTS) {
        return;
    }

    for (int i = 0; i < MAX_WAV_EVENTS; i++) {
        if (!WavEventActive[i]) {
            ActiveWavEventCount++;
            WavEventActive[i] = 1;
            WavEventPlaybackIndex[i] = 0;
            WavEventWav[i] = pwav;
            WavEventVolume[i] = (UnsignedFixedPoint)(volume * 65536.0);
            return;
        }
    }
    internal_error("Unable to find free wav slot!");
}

// Initialize a bike sound struct
void start_motor_sound(bool mot1) {
    motor_sound* pmot = mot1 ? &MotorSound1 : &MotorSound2;
    pmot->enabled = true;
    pmot->motor_state = MOTOR_START;
    pmot->playback_index_start = 0;
    pmot->previous_frequency = 1.0;
    pmot->next_frequency = 1.0;
}

// Turn off a bike sound struct
void stop_motor_sound(bool mot1) {
    motor_sound* pmot = mot1 ? &MotorSound1 : &MotorSound2;
    pmot->enabled = false;
    pmot->motor_state = MOTOR_START;
    pmot->playback_index_start = 0;
    pmot->previous_frequency = 1.0;
    pmot->next_frequency = 1.0;
}

// Mix a sound into the sound buffer, merging with other sounds
static void add_sound_data(short* dest, short* source, int length, UnsignedFixedPoint volume) {
    for (unsigned int i = 0; i < (unsigned int)length; i++) {
        dest[i] += short((source[i] * volume) >> 16);
    }
}

// Mix a sound into the sound buffer, merging with other sounds
static void add_sound_data(short* dest, short* source, int length) {
    for (int i = 0; i < length; i++) {
        dest[i] += source[i];
    }
}

// Play the bike sounds
static void add_motor_sounds(bool mot1, short* buffer, int buffer_size) {
    // Grab the motor and exit if turned off
    motor_sound* pmot = mot1 ? &MotorSound1 : &MotorSound2;
    if (!pmot->enabled) {
        return;
    }

    int copied_counter = 0;
    int source_length = -1;
    int source_index_end = -1;
    int fade_counter = -1;
    int i = -1;
    while (true) {
        switch (pmot->motor_state) {
        case MOTOR_START:
            // Bike turn on sound at start of level
            if ((unsigned int)(buffer_size + pmot->playback_index_start) > Pw1->size) {
                // Fill part of the buffer. Move on to MOTOR_IDLE
                source_length = Pw1->size - pmot->playback_index_start;
                add_sound_data(&buffer[copied_counter], &Pw1->samples[pmot->playback_index_start], source_length);
                copied_counter += source_length;
                pmot->motor_state = MOTOR_IDLE;
                pmot->playback_index_idle = FadeLength;
            } else {
                // Fill entire buffer
                source_length = buffer_size - copied_counter;
                add_sound_data(&buffer[copied_counter], &Pw1->samples[pmot->playback_index_start], source_length);
                pmot->playback_index_start += source_length;
                return;
            }
            break;
        case MOTOR_IDLE:
            // Idle bike sound
            if (pmot->gas) {
                // If we are pressing gas, immediately move on
                pmot->motor_state = MOTOR_IDLE_TO_GAS_START_TRANSITION;
                pmot->playback_index_gas_start = 0;
            } else {
                // Otherwise, just loop the idle sound
                int source_length = buffer_size - copied_counter;
                if ((unsigned int)source_length > Pw2->size - pmot->playback_index_idle) {
                    source_length = Pw2->size - pmot->playback_index_idle;
                    add_sound_data(&buffer[copied_counter], &Pw2->samples[pmot->playback_index_idle], source_length);
                    copied_counter += source_length;
                    pmot->playback_index_idle = 0;
                } else {
                    add_sound_data(&buffer[copied_counter], &Pw2->samples[pmot->playback_index_idle], source_length);
                    pmot->playback_index_idle += source_length;
                    return;
                }
            }
            break;
        case MOTOR_IDLE_TO_GAS_START_TRANSITION:
            // Start of gas fading transition
            source_length = buffer_size - copied_counter;
            source_index_end = pmot->playback_index_gas_start + source_length;
            if (source_index_end > FadeLength) {
                // Move on once we've done our initial samples
                source_index_end = FadeLength;
                pmot->motor_state = MOTOR_GAS_START;
            }
            // Fade the first 100 samples from idle bike sound Pw2 and beginning of gas sound Pw3
            fade_counter = 0;
            for (i = pmot->playback_index_gas_start; i < source_index_end; i++) {
                if ((unsigned int)pmot->playback_index_idle >= Pw2->size) {
                    pmot->playback_index_idle = 0;
                }
                double fade_percentage = i * FadeLengthReciprocal;
                buffer[copied_counter + fade_counter] =
                    (short)(buffer[copied_counter + fade_counter] + fade_percentage * Pw3->samples[i] +
                            (1 - fade_percentage) * Pw2->samples[pmot->playback_index_idle]);
                pmot->playback_index_idle++;
                fade_counter++;
            }
            copied_counter += fade_counter;
            pmot->playback_index_gas_start += fade_counter;
            if (copied_counter + fade_counter == buffer_size) {
                return;
            }
            break;
        case MOTOR_GAS_START:
            // Start of gas soound effect
            source_length = buffer_size - copied_counter;
            if ((unsigned int)source_length > Pw3->size - pmot->playback_index_gas_start) {
                source_length = Pw3->size - pmot->playback_index_gas_start;
                add_sound_data(&buffer[copied_counter], &Pw3->samples[pmot->playback_index_gas_start],
                               Pw3->size - pmot->playback_index_gas_start);
                copied_counter += source_length;
                pmot->motor_state = MOTOR_GASSING;
                if (mot1) {
                    Pw42_1->reset(FadeLength);
                } else {
                    Pw42_2->reset(FadeLength);
                }
                pmot->previous_frequency = 1.0;
            } else {
                add_sound_data(&buffer[copied_counter], &Pw3->samples[pmot->playback_index_gas_start], source_length);
                pmot->playback_index_gas_start += source_length;
                return;
            }
            break;
        case MOTOR_GASSING:
            // Gassing sound effect - variable playback speed based on wheel spin speed
            int source_length = buffer_size - copied_counter;
            if (!pmot->gas && source_length > FadeLength) {
                // We stopped gassing, go back to idle sound
                pmot->motor_state = MOTOR_IDLE;
                pmot->playback_index_idle = FadeLength;
                int previous_dt = (int)(65536.0 * pmot->previous_frequency);
                for (int i = 0; i < FadeLength; i++) {
                    wav2* Pw42;
                    double Pw42_sample;
                    double fade_percentage;
                    if (mot1) {
                        Pw42 = Pw42_1;
                    } else {
                        Pw42 = Pw42_2;
                    }
                    Pw42_sample = Pw42->get_next_sample(previous_dt);
                    fade_percentage = i / FadeLength;
                    // OBJDIFF major DISCREPANCY in this function, mainly here
                    buffer[copied_counter + i] = (int)(buffer[copied_counter + i] + Pw42_sample * fade_percentage +
                                                       Pw2->samples[i] * (1.0 - fade_percentage));
                }
                copied_counter += FadeLength;
            } else {
                int previous_dt = (int)(65536.0 * pmot->previous_frequency);
                int current_dt = (int)(65536.0 * pmot->next_frequency);
                int ddt = 0;
                if (source_length > 30) {
                    ddt = (int)((current_dt - previous_dt) / ((double)source_length));
                }
                for (int i = 0; i < source_length; i++) {
                    if (mot1) {
                        buffer[copied_counter + i] = Pw42_1->get_next_sample(previous_dt);
                    } else {
                        buffer[copied_counter + i] = Pw42_2->get_next_sample(previous_dt);
                    }
                    previous_dt += ddt;
                }
                pmot->previous_frequency = ((double)previous_dt) / 65536.0;
                return;
            }
            break;
        }
    }
}

// Squeak sound
static void add_friction_sound(short* buffer, int buffersize) {
    if (NextFrictionVolume < 0.1 && PreviousFrictionVolume < 0.1) {
        PreviousFrictionVolume = 0.0;
        return;
    }

    // Fade the volume from previous volume to current volume over the length of the provided sound buffer
    int previous_friction_volume = (int)(65536.0 * PreviousFrictionVolume);
    int next_friction_volume = (int)(65536.0 * NextFrictionVolume);
    int delta_friction_volume = (int)((next_friction_volume - previous_friction_volume) / ((double)buffersize));
    int sample_length = Pfriction->size;
    for (int i = 0; i < buffersize; i++) {
        int sample_value = Pfriction->samples[PfrictionIndex];
        PfrictionIndex++;
        if (PfrictionIndex >= sample_length) {
            PfrictionIndex = 0;
        }

        sample_value *= previous_friction_volume;
        buffer[i] += (short)(sample_value >> 16);

        previous_friction_volume += delta_friction_volume;
    }
    PreviousFrictionVolume = ((double)previous_friction_volume) / 65536.0;
}

// Generate the sound and paste it into the buffer
void audio_callback(short* buffer, int buffer_size) {
    if (!SoundSuccessfullyInitialized) {
        internal_error("audio_callback !SoundSuccessfullyInitialized!");
    }
    memset(buffer, 0, buffer_size * sizeof(short));
    if (Mute) {
        if (ActiveWavEventCount > 0) {
            ActiveWavEventCount = 0;
            for (int i = 0; i < MAX_WAV_EVENTS; i++) {
                WavEventActive[i] = 0;
            }
        }
        return;
    }

    if (buffer_size < 20) {
        internal_error("audio_callback buffer_size < 20!");
    }
    // Do both bike motor sounds, and then bike squeak sound
    add_motor_sounds(true, buffer, buffer_size);
    add_motor_sounds(false, buffer, buffer_size);
    add_friction_sound(buffer, buffer_size);

    // Mix in WavBank sound effects
    for (int i = 0; i < MAX_WAV_EVENTS; i++) {
        if (WavEventActive[i]) {
            int length = buffer_size;
            if ((unsigned int)length > WavEventWav[i]->size - WavEventPlaybackIndex[i]) {
                length = WavEventWav[i]->size - WavEventPlaybackIndex[i];
                WavEventActive[i] = 0;
                ActiveWavEventCount--;
                if (ActiveWavEventCount < 0) {
                    internal_error("ActiveWavEventCount < 0 !");
                }
            }
            add_sound_data(buffer, &WavEventWav[i]->samples[WavEventPlaybackIndex[i]], length, WavEventVolume[i]);
            WavEventPlaybackIndex[i] += length;
        }
    }
}

static char MixerBuffer[8400];

// Interface between Direct Sound and our sound engine
void CustomMixer(void* lpvPtr1, int dwBytes1, void* lpvPtr2, int dwBytes2, int use_16bit_audio) {
    if (!Mute && getstatesoundon()) {
        if (use_16bit_audio) {
            if (lpvPtr2) {
                int dwBytes = dwBytes1 + dwBytes2;
                audio_callback((short*)MixerBuffer, dwBytes / 2);
                memcpy(lpvPtr1, MixerBuffer, dwBytes1);
                dwBytes1 = (dwBytes1) / 2;
                // memcpy(lpvPtr2, MixerBuffer + dwBytes1, dwBytes2); // OBJDIFF
                // return;
            } else {
                audio_callback((short*)lpvPtr1, dwBytes1 / 2);
                return;
            }
        } else {
            if (lpvPtr2) {
                int dwBytes = dwBytes1 + dwBytes2;
                audio_callback((short*)MixerBuffer, dwBytes);
                // Convert from 16-bit into 8-bit sound data
                for (int i = 0; i < dwBytes1; i++) {
                    MixerBuffer[i] = (((short*)MixerBuffer)[i] >> 8) - 0x80;
                }
                memcpy(lpvPtr1, MixerBuffer, dwBytes1);
                // memcpy(lpvPtr2, MixerBuffer + dwBytes1, dwBytes2); // OBJDIFF
                // return;
            } else {
                audio_callback((short*)MixerBuffer, dwBytes1);
                // Convert from 16-bit into 8-bit sound data
                for (int i = 0; i < dwBytes1; i++) {
                    MixerBuffer[i] = (((short*)MixerBuffer)[i] >> 8) - 0x80;
                }
                memcpy(lpvPtr1, MixerBuffer, dwBytes1);
                return;
            }
        }
        memcpy(lpvPtr2, MixerBuffer + dwBytes1, dwBytes2); // OBJDIFF
    } else {
        // Muted
        int val = use_16bit_audio ? 0 : 0x80;
        if (lpvPtr1) {
            memset(lpvPtr1, val, dwBytes1);
        }
        if (lpvPtr2) {
            memset(lpvPtr2, val, dwBytes2);
        }
    }
}

// Wait in milliseconds
void freeze_os(int milliseconds) {
    double current_time = stopwatch_get();
    while (stopwatch_get() / 182.0 < current_time / 182.0 + milliseconds / 1000.0) {
        mv_check();
    }
}