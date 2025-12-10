#pragma once

class pic8;

#define ANIM_WIDTH 40
#define ANIM_MAX_FRAMES 1000

/* Animated object: Food, Killer, Exit, and menu Red Helmet */
class anim {
  private:
    int framecount;                  // Number of frames
    pic8* ppiclist[ANIM_MAX_FRAMES]; // Picture for each frame
  public:
    anim(pic8* psource, const char* error_filename);
    ~anim();
    pic8* get_frame_by_time(double time);
    pic8* get_frame_by_index(int index);
    void make_helmet();
};