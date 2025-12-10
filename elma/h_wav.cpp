#include "h_wav.h"
#include "qopen.h"
#include "w_v.h"
#include "all.h"

// Hang .Wav -> Sound .Wav Class

// Allocate memory for the class object
void wav::allocate() {
    if (size > 1000000) {
        internal_error("wav::alloc size > 1000000!");
    }
    samples = new signed short[size];
    if (!samples) {
        external_error("wav::alloc memory!");
    }
}

// Make sure the filename ends in .wav
static void assert_filename_is_wav(const char* filename) {
    int i = strlen(filename) - 1;
    while (i > 0) {
        if (filename[i] == '.') {
            if (strcmpi(".wav", &filename[i]) == 0) {
                return;
            } else {
                internal_error("assert_filename_is_wav not .wav!");
            }
        }
        i--;
    }
    internal_error("assert_filename_is_wav no extension!");
}

// .wav header format
struct wavheader {
    // riff
    char riff[4];
    int riff_size;
    char wave[4];
    // fmt
    char fmt[4];
    int fmt_size;
    short format;
    short channels;
    int sample_rate;
    int byte_rate;
    short block_align;
    short bits_per_sample;
    // data:
    char data[4];
    int data_size;
};

// Open a wav file from file
wav::wav(const char* filename, double max_volume, int start, int end) {
    // Make sure we open a .wav file and not a .raw file
    samples = nullptr;
    assert_filename_is_wav(filename);
    FILE* h = qopen(filename, "rb");
    if (!h) {
        internal_error("Failed to open wav file: ", filename);
    }

    // Read the header
    wavheader header;
    if (sizeof(wavheader) != 44) {
        internal_error("sizeof( wavheader ) != 44!");
    }

    if (fread(&header, 1, 44, h) != 44) {
        internal_error("Failed to read wav file header!");
    }

    // Hardcoded assumption that we are dealing with 16-bit data
    int source_length = header.data_size;

    int entire_sample = 1;
    if (end <= 0) {
        entire_sample = 0;
    }
    int target_length = end - start;
    if (!entire_sample) {
        start = 0;
        target_length = source_length / 2;
    }
    if (header.channels != 1) {
        internal_error("Wav file is not mono!: ", filename);
    }
    if (source_length % 2) {
        internal_error("16-bit wav file must have an even number of data bytes");
    }
    size = target_length;
    if (start + target_length > source_length / 2) {
        internal_error("wav::wav end is out of range!");
    }
    allocate();
    qseek(h, start * 2, SEEK_CUR);
    if (fread(samples, 1, size * 2, h) != size * 2) {
        internal_error("Failed to read wav file: ", filename);
    }

    qclose(h);

    // Scale the audio to the target max amplitude by measuring the current max amplitude
    // then scaling everything
    int max_amplitude = 1;
    for (unsigned int i = 0; i < size; i++) {
        if (samples[i] > 0) {
            if (samples[i] > max_amplitude) {
                max_amplitude = samples[i];
            }
        } else {
            if (-samples[i] > max_amplitude) {
                max_amplitude = -samples[i];
            }
        }
    }
    double ratio = 32000.0 * max_volume / double(max_amplitude);
    for (unsigned int i = 0; i < size; i++) {
        samples[i] = (short)(samples[i] * ratio);
    }
}

// Loop sound by fading together the first and last n samples
// then deleting the last n samples
void wav::loop(int n) {
    if ((unsigned int)n >= size) {
        internal_error("n >= size!");
    }
    for (int i = 0; i < n; i++) {
        double ratio = ((double)i) / n;
        samples[i] = (short)(ratio * samples[i] + (1 - ratio) * samples[size - n + i]);
    }
    size -= n;
}

// Fade the last n samples with the first n samples of pwav
// Sound could be bit glitchy because we should chop off the first n samples of pwav
// but we don't actually do this, causing a repeat of the same sound. However, luckily Balazs just skips these first n
// samples in the actual code, so no bug occurs
void wav::fade(wav* pwav, int n) {
    if ((unsigned int)n >= size) {
        internal_error("n >= size!");
    }
    if ((unsigned int)n >= pwav->size) {
        internal_error("n >= pwav->size!");
    }
    for (int i = 0; i < n; i++) {
        double ratio = ((double)i) / n;
        samples[size - n + i] = (short)((1 - ratio) * samples[i] + ratio * pwav->samples[i]);
    }
}

// Scale all the samples by the provided value
void wav::volume(double ratio) {
    for (unsigned int i = 0; i < size; i++) {
        samples[i] = (int)(samples[i] * ratio);
    }
}

// wav2 class that can play samples back at variable speed (throttle sound)
wav2::wav2(wav* pwav) {
    sample_deltas = nullptr;
    samples = pwav->samples;
    if (pwav->size > 64000) {
        internal_error("wav2 size > 64000!");
    }
    // Calculate the delta between each two samples
    sample_deltas = new short[pwav->size];
    if (!sample_deltas) {
        external_error("memory");
    }
    for (unsigned int i = 0; i < pwav->size - 1; i++) {
        sample_deltas[i] = samples[i + 1] - samples[i];
    }
    sample_deltas[pwav->size - 1] = samples[0] - samples[pwav->size - 1];
    size = pwav->size * 65536;
    offset = 0;
    offset_fraction = (unsigned short*)&offset;
    offset_integer = offset_fraction + 1;
}

// Set the sample playback position to the specified index
void wav2::reset(int index) {
    if (index < 0) {
        offset = 0;
    } else {
        offset = index * 65536;
    }
}

// Get the sample after incrementing the time
// dt and offset are fixed-point numbers (Q16.16)
// https://en.wikipedia.org/wiki/Fixed-point_arithmetic
// We interpolate the sample value between two samples based on offset
short wav2::get_next_sample(UnsignedFixedPoint dt) {
    offset += dt;
    if (offset >= size) {
        offset -= size;
    }
    return samples[*offset_integer] + ((sample_deltas[*offset_integer] * (*offset_fraction)) >> 16);
}
