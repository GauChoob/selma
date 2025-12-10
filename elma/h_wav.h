#pragma once

/**
 * A Q16.16 fixed-point number. The upper 16 bits represents the integer amount,
 * and the lower 16 bits represent the decimal part of the number. So for
 * example, 0x00010000 is 1.0, 0x00018000 is 1.5, 0x00020000 is 2.0, etc
 * Some helpful links:
 * https://en.wikipedia.org/wiki/Fixed-point_arithmetic
 * https://en.wikipedia.org/wiki/Q_(number_format)
 */
typedef unsigned int UnsignedFixedPoint;

class wav {
    void allocate();

  public:
    signed short* samples;
    unsigned size;

    wav(const char* filename, double max_volume, int start = -1, int end = -1);
    void loop(int n);
    void fade(wav* pwav, int n);
    void volume(double ratio);
};

class wav2 {
    short *samples, *sample_deltas;
    UnsignedFixedPoint size, offset;
    unsigned short *offset_fraction, *offset_integer;

  public:
    wav2(wav* pwav);
    void reset(int index = -1);
    short get_next_sample(UnsignedFixedPoint dt);
};
