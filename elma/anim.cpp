#include "anim.h"
#include "kiraj320.h"
#include "pic8.h"
#include "w_v.h"
#include "all.h"

// Animations: Food, Killer, Exit, Red Helmet

// Convert a picture into a series of pictures making up an animation
anim::anim(pic8* psource, const char* error_filename) {
    framecount = 0;
    memset(ppiclist, 0, sizeof(ppiclist));

    // Get total number of animation frames
    if (psource->getxsize() % ANIM_WIDTH != 0) {
        char tmp[80];
        sprintf(tmp, "Picture xsize must be a multiply of %d!", ANIM_WIDTH);
        external_error(tmp, error_filename);
    }
    framecount = psource->getxsize() / ANIM_WIDTH;
    if (framecount < 0) {
        internal_error("uiuiotb");
    }
    if (framecount > ANIM_MAX_FRAMES) {
        char tmp[80];
        sprintf(tmp, "Too many frames in picture! Max frame is %d!", ANIM_MAX_FRAMES);
        external_error(tmp, error_filename);
    }

    // Split the picture into the frames
    for (int i = 0; i < framecount; i++) {
        ppiclist[i] = new pic8(ANIM_WIDTH, ANIM_WIDTH);
        blit8(ppiclist[i], psource, -i * ANIM_WIDTH, 0);
        flip_pic(ppiclist[i]);
        create_transparency_data(ppiclist[i], psource->gpixel(0, 0));
    }
}
anim::~anim() {
    framecount = 0;
    for (int i = 0; i < ANIM_MAX_FRAMES; i++) {
        if (ppiclist[i]) {
            delete ppiclist[i];
            ppiclist[i] = nullptr;
        }
    }
}

// Get a frame based on time, where the time is given as milliseconds*0.182*0.0024.
// Therefore the framerate is 31.2 fps
const double FrameTimestep = 0.014;
pic8* anim::get_frame_by_time(double time) { return ppiclist[(int)(time / FrameTimestep) % framecount]; }

// Get a frame based on index
pic8* anim::get_frame_by_index(int index) {
    if (index < 0 || index >= framecount) {
        internal_error("get_frame_by_index index out of range");
    }
    return ppiclist[index];
}

// The red helmet is actually 41 pixels high, but the class makes 40x40 images
// So let's add the top row to each frame
void anim::make_helmet() {
    for (int i = 0; i < framecount; i++) {
        // Create a new pic of 40x41 and paste the old picture
        pic8* ppic = new pic8(ANIM_WIDTH, ANIM_WIDTH + 1);
        unsigned char transparency = ppiclist[i]->gpixel(0, 0);
        ppic->fill_box(transparency);
        blit8(ppic, ppiclist[i], 0, 1);

        // Find the first solid pixel in row #1 at (x1, 1)
        // Get the color at (x1,1)
        // Draw this color in row #0 from x1 + 4 to the right border
        int x1;
        for (x1 = 0; x1 < ANIM_WIDTH; x1++) {
            unsigned char color = ppic->gpixel(x1, 1);
            if (color != transparency) {
                for (int x2 = x1 + 4; x2 < 40; x2++) {
                    ppic->ppixel(x2, 0, ppic->gpixel(x1 + 3, 1));
                }
                break;
            }
        }

        // Trim 3 pixels off the right side in row #0
        for (x1 = ANIM_WIDTH - 1; x1 > 0; x1--) {
            unsigned char color = ppic->gpixel(x1, 1);
            if (color != transparency) {
                for (int x2 = x1 - 3; x2 < ANIM_WIDTH; x2++) {
                    ppic->ppixel(x2, 0, transparency);
                }
                break;
            }
        }

        // Regenerate transparency data
        create_transparency_data(ppic, ppic->gpixel(0, 0));

        // Delete old picture
        delete ppiclist[i];
        ppiclist[i] = ppic;
    }
}