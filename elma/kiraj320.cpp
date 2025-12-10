#include "kiraj320.h"
#include "adatok.h"
#include "anim.h"
#include "d_pic.h"
#include "digit.h"
#include "doboz.h"
#include "ecset.h"
#include "edituj.h"
#include "fogocska.h"
#include "kozos.h"
#include "lejatszo.h"
#include "lgrfile.h"
#include "pic8.h"
#include "topol.h"
#include "w_dd.h"
#include "w_s.h"
#include "w_v.h"
#include "all.h"

// Render game

static int MinimapWidth, MinimapHeight;
static int MinimapX, MinimapDx;

int ScreenRedrawCounterInitial = 10; // Value when resetting ScreenRedrawCounter
int ScreenRedrawCounter = 0;         // Number of times to recalculate entire screen including QFRAME/Bike visibility

static double VisibleFraction = 1.0;      // Screen size (+/- buttons)
static double VisibleScalingFactor = 1.1; // Screen size scaling factor

// Screen boundaries in elmameters with a 1-2 pixel buffer for rendering affine_pic
double AffineScreenLeft, AffineScreenRight, AffineScreenTop, AffineScreenBottom;

// Camera vertical offset, Camera horizontal offset, Camera width
static double CameraY, CameraX, CameraDx;

// Left and right screen borders
int ViewpointLeft, ViewpointRight = SCREEN_WIDTH - 1;
// Player 1 up/down border
int ViewpointTop1, ViewpointBottom1 = SCREEN_HEIGHT - 1;
// Player 2 up/down border
int ViewpointTop2, ViewpointBottom2;
// Screen width and height
int ViewpointWidth = SCREEN_WIDTH, ViewpointHeight = SCREEN_HEIGHT;

pic8* Viewpoint; // Temporary pic that generates a subview of the screen

void increase_screen_size() {
    VisibleFraction *= VisibleScalingFactor;
    if (VisibleFraction > 1.0) {
        VisibleFraction = 1.0;
        ScreenRedrawCounter = ScreenRedrawCounterInitial;
        return;
    }
    ScreenRedrawCounter = ScreenRedrawCounterInitial;
    return;
}

void decrease_screen_size() {
    VisibleFraction /= VisibleScalingFactor;
    if (VisibleFraction < 0.7) {
        VisibleFraction = 0.7;
        ScreenRedrawCounter = ScreenRedrawCounterInitial;
        return;
    }
    ScreenRedrawCounter = ScreenRedrawCounterInitial;
    return;
}

// Calculate position of screen for player 1 and 2
void calculate_viewpoints(bool splitscreen) {
    // Calculate screen size
    ViewpointTop2 = 100;
    ViewpointBottom2 = 200;
    double visible_fraction = VisibleFraction * 1.001;
    ViewpointWidth = (int)(visible_fraction * SCREEN_WIDTH);
    ViewpointHeight = (int)(visible_fraction * SCREEN_HEIGHT);
    ViewpointLeft = (SCREEN_WIDTH - ViewpointWidth) / 2;
    ViewpointTop1 = (SCREEN_HEIGHT - ViewpointHeight) / 2;
    ViewpointRight = ViewpointLeft + ViewpointWidth - 1;
    ViewpointBottom1 = ViewpointTop1 + ViewpointHeight - 1;
    if (splitscreen) {
        ViewpointHeight = SCREEN_HEIGHT / 2 - 6;
        ViewpointTop1 = SCREEN_HEIGHT / 2 + 6;
        ViewpointBottom1 = SCREEN_HEIGHT - 1;
        ViewpointTop2 = 0;
        ViewpointBottom2 = ViewpointHeight - 1;
    }

    // Calculate border for rendering affine_pic
    AffineScreenLeft = 2.0;
    AffineScreenTop = 2.0;
    AffineScreenRight = ViewpointWidth - 3.0;
    AffineScreenBottom = ViewpointHeight - 3.0;

    // Calculate camera position
    CameraX = (SCREEN_WIDTH / MetersToPixels) * 0.15;
    CameraDx = ViewpointWidth / MetersToPixels - (2 * CameraX);
    CameraY = ViewpointHeight / MetersToPixels * 0.5;

    // Calculate minimap
    double view_fraction = sqrt(((double)ViewpointHeight) / ((double)SCREEN_HEIGHT));
    MinimapWidth = (int)(view_fraction * 140.0);
    MinimapHeight = (int)(view_fraction * 70.0);
    MinimapX = (int)((VisibleFraction - 0.6) * 100.0);
    MinimapDx = ViewpointWidth - MinimapWidth - MinimapX * 2;
}

// Flip a picture upside-down
// TODO we could just change the pointer references in most cases
void flip_pic(pic8* ppic) {
    for (int y1 = 0; y1 < ppic->getysize() / 2; y1++) {
        int y2 = ppic->getysize() - 1 - y1;
        unsigned char* prow1 = ppic->rows[y1];
        unsigned char* prow2 = ppic->rows[y2];
        int xsize = ppic->getxsize();
        for (int x = 0; x < xsize; x++) {
            unsigned char tmp = prow1[x];
            prow1[x] = prow2[x];
            prow2[x] = tmp;
        }
    }
}

static double BikeFrameX = -1;
static double BikeFrameY = -1;
static vect2 BikeFrameI, BikeFrameJ, BikeFrameR;
static vect2 BikeFrameIPixels, BikeFrameJPixels, BikeFrameRPixels;

// Save a screenshot if requested
static void check_snap(pic8* ppic) {
    if (ScreenshotRequested) {
        ScreenshotRequested = false;
        int i = 0;
        while (true) {
            char filename[20];
            if (i < 10) {
                sprintf(filename, "snap0%d.pcx", i);
            } else {
                sprintf(filename, "snap%d.pcx", i);
            }
            if (access(filename, 0) != 0) {
                flip_pic(ppic);
                ppic->save(filename, Plgr->palette);
                flip_pic(ppic);
                break;
            }
            i++;
        }
    }
}

// Cover the screen with QFRAME
static void redraw_background(pic8* ppic) {
    for (int i = 0; i < SCREEN_HEIGHT; i += Plgr->pframe->getysize()) {
        for (int j = 0; j < SCREEN_WIDTH; j += Plgr->pframe->getxsize()) {
            blit8(ppic, Plgr->pframe, j, i);
        }
    }
}

// Render the entire screen
void render_game(double time, bike_metadata* pmetadata1, bike_metadata* pmetadata2, bool minimap1, bool timer1,
                 bool minimap2, bool timer2) {
    // Determine who we are going to draw (player 1, player 2 or both)
    bool splitscreen = false;
    int draw_a = true;
    if (!Single) {
        if (!pmetadata1->player_visibility && !pmetadata2->player_visibility) {
            internal_error("render_game nobody visible!");
        }
        if (!pmetadata1->player_visibility || !pmetadata2->player_visibility) {
            draw_a = pmetadata1->player_visibility != 0;
        } else {
            splitscreen = true;
        }
    }

    // Get the screen, upside-down
    pic8* ppic = lock_backbuffer_pic();

    // Create a temp pic that will contain a subview of the screen
    if (!Viewpoint) {
        Viewpoint = new pic8(10, SCREEN_HEIGHT);
    }

    // If we need to recalculate the screen position, do it and draw QFRAME
    if (ScreenRedrawCounter > 0) {
        ScreenRedrawCounter -= 1;
        calculate_viewpoints(splitscreen);
        redraw_background(ppic);
    }
    // Draw 1 or 2 players
    if (splitscreen) {
        Viewpoint->subview(ViewpointLeft, ViewpointTop1, ViewpointRight, ViewpointBottom1, ppic);
        render_viewpoint(1, Viewpoint, time, Pmot1, pmetadata1, minimap1, timer1, Pmot2, pmetadata2);
        Viewpoint->subview(ViewpointLeft, ViewpointTop2, ViewpointRight, ViewpointBottom2, ppic);
        render_viewpoint(0, Viewpoint, time, Pmot2, pmetadata2, minimap2, timer2, Pmot1, pmetadata1);
    } else {
        Viewpoint->subview(ViewpointLeft, ViewpointTop1, ViewpointRight, ViewpointBottom1, ppic);
        if (draw_a) {
            render_viewpoint(1, Viewpoint, time, Pmot1, pmetadata1, minimap1, timer1, Pmot2, pmetadata2);
        } else {
            render_viewpoint(0, Viewpoint, time, Pmot2, pmetadata2, minimap2, timer2, Pmot1, pmetadata1);
        }
    }

    // Save screenshot and update sound
    check_snap(ppic);
    AppMixIntoPrimaryBuffer();

    unlock_backbuffer_pic();
}

// Render a subview representing one player
// TODO this function is probably static in source code
void render_viewpoint(bool player1, pic8* ppic, double time, motorst* pmot, bike_metadata* pmetadata, bool minimap,
                      bool timer, motorst* pmot_other, bike_metadata* pmetadata_other) {
    // Calculate bike position and corner of screen
    vect2 bike_center = pmot->bike.r;
    vect2 topleft_corner(bike_center.x - (CameraX + pmetadata->gravity_flipped_data.camera_turn_position * CameraDx),
                         bike_center.y - CameraY);

    // Draw the background
    Pcanvas_background->render(player1, ppic, topleft_corner, 0, 0, ViewpointWidth - 1, ViewpointHeight - 1);
    AppMixIntoPrimaryBuffer();

    // Draw all the objects
    int x;
    int y;
    Pcanvas_background->convert_meters_to_pixels(topleft_corner, &x, &y);
    int x1 = x - (ANIM_WIDTH + 2);
    int y1 = y - (ANIM_WIDTH + 2);
    int x2 = x + SCREEN_WIDTH;
    int y2 = y + SCREEN_HEIGHT;
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        object* pobj = Ptop->objects[i];
        if (!pobj) {
            break;
        }
        if (pobj->type == TYPE_START) {
            continue;
        }
        if (pobj->type == TYPE_FOOD && pobj->active == 0) {
            continue;
        }
        if (!Single && FlagTag && pobj->type == TYPE_EXIT) {
            continue;
        }
        if (pobj->canvas_x < x1 || pobj->canvas_y < y1 || pobj->canvas_x > x2 || pobj->canvas_y > y2) {
            continue;
        }
        int phase = 0;
        pic8* pobj_pic = nullptr;
        if (State->animatedobjects) {
            switch (pobj->type) {
            case TYPE_EXIT:
                pobj_pic = Plgr->pexit->get_frame_by_time(time);
                phase = (int)(sin(time * 15.5 + pobj->floating_phase) * 5.0);
                break;
            case TYPE_FOOD:
                pobj_pic = Plgr->foods[pobj->animation % Plgr->food_anim_count]->get_frame_by_time(time);
                phase = (int)(sin(time * 15.5 + pobj->floating_phase) * 5.0);
                break;
            case TYPE_KILLER:
                pobj_pic = Plgr->pkiller->get_frame_by_time(time);
                break;
            default:
                internal_error("render_viewpoint unknown type 1");
                break;
            }
        } else {
            switch (pobj->type) {
            case TYPE_EXIT:
                pobj_pic = Plgr->pexit->get_frame_by_index(0);
                break;
            case TYPE_FOOD:
                pobj_pic = Plgr->foods[pobj->animation % Plgr->food_anim_count]->get_frame_by_index(0);
                break;
            case TYPE_KILLER:
                pobj_pic = Plgr->pkiller->get_frame_by_index(0);
                break;
            default:
                internal_error("render_viewpoint unknown type 2");
                break;
            }
        }
        blit8(ppic, pobj_pic, pobj->canvas_x - x, pobj->canvas_y - y + phase);
    }

    // Make sure we select the right bike for player 1 and 2
    bike_pictures* pbike1 = &Plgr->bike1;
    bike_pictures* pbike2 = &Plgr->bike2;
    if ((State->aplayerabike && !player1) || (!State->aplayerabike && player1)) {
        pbike1 = &Plgr->bike2;
        pbike2 = &Plgr->bike1;
    }

    // Draw the other bike
    if (!Single) {
        vect2 screen_center(topleft_corner.x + SCREEN_WIDTH / 2 * PixelsToMeters,
                            topleft_corner.y + (SCREEN_HEIGHT / 2) * PixelsToMeters);
        double distance = abs(pmot_other->bike.r - screen_center);
        double max_distance = SCREEN_WIDTH * 27 / 32 * PixelsToMeters;
        if (distance < max_distance) {
            render_bike(!player1, ppic, time, topleft_corner, pmot_other, pmetadata_other, pbike2);
        }
    }

    // Draw the main bike
    render_bike(player1, ppic, time, topleft_corner, pmot, pmetadata, pbike1);

    // Draw the foreground
    Pcanvas_foreground->render(player1, ppic, topleft_corner, 0, 0, ViewpointWidth - 1, ViewpointHeight - 1);

    // Draw the minimap
    if (minimap) {
        if (Single) {
            render_minimap(player1, ppic, pmetadata->gravity_flipped_data.camera_turn_position, bike_center, nullptr);
        } else {
            render_minimap(player1, ppic, pmetadata->gravity_flipped_data.camera_turn_position, bike_center,
                           pmot_other);
        }
    }

    // Draw the timer
    double flagtag_time = -1.0;
    if (!Single) {
        if (player1) {
            flagtag_time = FlagTimeA;
        } else {
            flagtag_time = FlagTimeB;
        }
    }
    if (timer) {
        if (FlagTag) {
            draw_timers(BestTime, flagtag_time, time, ppic, ViewpointWidth, ViewpointHeight);
        } else {
            draw_timers(BestTime, -1.0, time, ppic, ViewpointWidth, ViewpointHeight);
        }
    }
}

// Draw a 3x3 object in the minimap
static void draw_minimap_icon(pic8* ppic, int x, int y, unsigned char palette_id) {
#ifdef TEST
    if (x < 1 || x >= ppic->getxsize() - 1 || y < 1 || y >= ppic->getysize() - 1) {
        internal_error("draw_minimap_icon out of bounds!");
    }
#endif
    unsigned char* prow = ppic->rows[y - 1];
    prow[x - 1] = palette_id;
    prow[x] = palette_id;
    prow[x + 1] = palette_id;
    prow = ppic->rows[y + 1];
    prow[x - 1] = palette_id;
    prow[x] = palette_id;
    prow[x + 1] = palette_id;
    ppic->ppixel(x - 1, y, palette_id);
    ppic->ppixel(x + 1, y, palette_id);
}

// Draw a subview representing the minimap
void render_minimap(bool player1, pic8* ppic, double camera_position, vect2 bike_center, motorst* pmot_other) {
    // Calculate bike position and bottom-left corner of screen
    double framex = (MinimapWidth * MinimapScaleFactor) * PixelsToMeters;
    double framey = (MinimapHeight * MinimapScaleFactor) * PixelsToMeters;
    vect2 bike_pos((camera_position * 0.6 + 0.2) * framex, 0.5 * framey);
    vect2 topleft_corner = bike_center - bike_pos;

    // Draw the background
    int minimap_x1 = (int)(MinimapX + MinimapDx * camera_position);
    int minimap_x2 = minimap_x1 + MinimapWidth - 1;
    int minimap_y1 = 1;
    int minimap_y2 = MinimapHeight;
    Pcanvas_minimap->render_minimap(player1, ppic, topleft_corner, minimap_x1, minimap_y1, minimap_x2, minimap_y2);

    // Draw the objects
    int corner_x;
    int corner_y;
    Pcanvas_minimap->convert_meters_to_pixels(topleft_corner, &corner_x, &corner_y);
    int x1 = corner_x;
    int y1 = corner_y;
    int x2 = corner_x + MinimapWidth - 1;
    int y2 = corner_y + MinimapHeight - 1;
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        object* pobj = Ptop->objects[i];
        if (!pobj) {
            break;
        }
        // TODO can be easily simplified
        bool draw_food;
        if (pobj->type == TYPE_FOOD && pobj->active) {
            draw_food = true;
        } else {
            draw_food = false;
        }
        bool draw_exit;
        if ((Single || !FlagTag) && pobj->type == TYPE_EXIT) {
            draw_exit = true;
        } else {
            draw_exit = false;
        }
        if (!draw_food && !draw_exit) {
            continue;
        }
        if (pobj->minimap_canvas_x < x1 || pobj->minimap_canvas_y < y1 || pobj->minimap_canvas_x > x2 ||
            pobj->minimap_canvas_y > y2) {
            continue;
        }
        if (pobj->type == TYPE_FOOD) {
            draw_minimap_icon(ppic, minimap_x1 + pobj->minimap_canvas_x - corner_x,
                              minimap_y1 + pobj->minimap_canvas_y - corner_y, Plgr->minimap_food_palette_id);
        } else {
            draw_minimap_icon(ppic, minimap_x1 + pobj->minimap_canvas_x - corner_x,
                              minimap_y1 + pobj->minimap_canvas_y - corner_y, Plgr->minimap_exit_palette_id[0]);
        }
    }

    // Make sure we choose the right color for each bike
    unsigned char bike1_id = Plgr->minimap_bike1_palette_id;
    unsigned char bike2_id = Plgr->minimap_bike2_palette_id;
    if ((State->aplayerabike && !player1) || (!State->aplayerabike && player1)) {
        bike1_id = Plgr->minimap_bike2_palette_id;
        bike2_id = Plgr->minimap_bike1_palette_id;
    }

    // Draw the other bike
    if (pmot_other) {
        vect2 pos = pmot_other->bike.r - topleft_corner;
        int x = (int)(minimap_x1 + pos.x * MetersToPixels / MinimapScaleFactor);
        int y = (int)(minimap_y1 + pos.y * MetersToPixels / MinimapScaleFactor);
        if (x >= minimap_x1 && x <= minimap_x2 && y >= minimap_y1 && y <= minimap_y2) {
            draw_minimap_icon(ppic, x, y, bike2_id);
        }
    }
    // Draw the main bike
    int x = minimap_x1 + (int)(bike_pos.x * MetersToPixels / MinimapScaleFactor);
    int y = minimap_y1 + (int)(bike_pos.y * MetersToPixels / MinimapScaleFactor);
    draw_minimap_icon(ppic, x, y, bike1_id);

    // Draw minimap border
    minimap_x1 -= 1;
    minimap_x2 += 1;
    minimap_y1 -= 1;
    minimap_y2 += 1;
    for (int i = minimap_y1; i <= minimap_y2; i++) {
        ppic->ppixel(minimap_x1, i, Plgr->minimap_border_palette_id);
        ppic->ppixel(minimap_x2, i, Plgr->minimap_border_palette_id);
    }
    memset(&ppic->rows[minimap_y1][minimap_x1 + 1], Plgr->minimap_border_palette_id, MinimapWidth);
    memset(&ppic->rows[minimap_y2][minimap_x1 + 1], Plgr->minimap_border_palette_id, MinimapWidth);
}

// Render a affine_pic (remember all affine_pic images are loaded sideways in the lgr)
// a = middle left of affine_pic position
// b = middle right of affine_pic position
// Stretch a by a_stretch in elmameters and b by b_stretch in elmameters
// height represents the other dimension's length
// flip will flip the image
static void render_affine(vect2 a, vect2 b, pic8* ppic, double height, affine_pic* paffine, double a_stretch,
                          double b_stretch, bool flip) {
    vect2 unit_vector = get_unit_vector(b - a);
    b = b + unit_vector * b_stretch;
    a = a - unit_vector * a_stretch;
    vect2 u = b - a;
    vect2 v;
    if (flip) {
        v = rotate_90_degrees(unit_vector) * height;
    } else {
        v = rotate_negative_90_degrees(unit_vector) * height;
    }
    a = a - v;

    a.x *= MetersToPixels;
    a.y *= MetersToPixels;
    u.x *= MetersToPixels;
    u.y *= MetersToPixels;
    v.x *= MetersToPixels;
    v.y *= MetersToPixels;
    draw_affine_pic(ppic, paffine, u, v * 2.0, a);
}

// Render a wheel or head affine_pic
static void render_rigidbody(vect2 r, double radius, double rotation, pic8* ppic, affine_pic* paffine, bool flip) {
    vect2 vfel(cos(rotation) * radius, sin(rotation) * radius);
    if (flip) {
        render_affine(r + vfel, r - vfel, ppic, radius, paffine, 0.0, 0.0, flip);
    } else {
        render_affine(r - vfel, r + vfel, ppic, radius, paffine, 0.0, 0.0, flip);
    }
}

// Render a bike fragment
static void render_bike_part(pic8* ppic, affine_pic* paffine, bike_box* pbox) {
    vect2 r = BikeFrameIPixels * ((pbox->x1 + 260) - BikeFrameX) + BikeFrameJPixels * (BikeFrameY - (pbox->y1 + 260)) +
              BikeFrameRPixels;
    vect2 u = BikeFrameIPixels * (pbox->x2 - pbox->x1);
    vect2 v = BikeFrameJPixels * (pbox->y1 - pbox->y2);

    draw_affine_pic(ppic, paffine, u, v, r);
}

// Render an entire bike/kuski
void render_bike(bool player1, pic8* ppic, double time, vect2 topleft_corner, motorst* pmot, bike_metadata* pmetadata,
                 bike_pictures* pbike) {
    double arm_position = pmetadata->arm_position;
    double turn_position = pmetadata->bike_flipped_data.bike_turn_position;

    // Check to see if bike is turning, and calculate the progress from -1.0 to 1.0 using cos
    bool is_turning = false;
    StretchEnabled = false;
    if (turn_position < 0.999) {
        is_turning = true;
        turn_position = -cos(turn_position * Pi);
    }

    // Calculate wheel position relative to screen
    vect2 left_wheel_r = (pmot->left_wheel.r - topleft_corner);
    vect2 right_wheel_r = (pmot->right_wheel.r - topleft_corner);

    // If turning, we will be rendering one wheel in the foreground (usually they are rendered in background)
    bool left_wheel_in_background = true;
    bool right_wheel_in_background = true;
    if (is_turning) {
        if ((turn_position > 0.0 && !pmot->flipped_bike) || (turn_position <= 0.0 && pmot->flipped_bike)) {
            left_wheel_in_background = false;
        } else {
            right_wheel_in_background = false;
        }
    }

    // Render background wheels
    if (left_wheel_in_background) {
        render_rigidbody(left_wheel_r, WheelBackgroundRenderRadius, pmot->left_wheel.rotation, ppic, pbike->pwheel,
                         false);
    }
    if (right_wheel_in_background) {
        render_rigidbody(right_wheel_r, WheelBackgroundRenderRadius, pmot->right_wheel.rotation, ppic, pbike->pwheel,
                         false);
    }

    // Get the bike position and angle
    vect2 bike_center = pmot->bike.r - topleft_corner;
    vect2 bike_i = vect2(cos(pmot->bike.rotation), sin(pmot->bike.rotation));

    // If bike is turning, set affinitas to squish the bike
    vect2 bike_j = rotate_90_degrees(bike_i);
    if (is_turning) {
        StretchEnabled = true;
        set_stretch_transformation_parameters(bike_center, bike_i, turn_position, MetersToPixels);
    }

    // If the bike is turned, flip the bike
    // Swap the wheels temporarily for the purposes of drawing the suspension
    if (pmot->flipped_bike) {
        bike_i = Vect2null - bike_i;
        vect2 tmpv = left_wheel_r;
        left_wheel_r = right_wheel_r;
        right_wheel_r = tmpv;
    }

    // Bike frame calculations. Rotate the bike frame by 0.62 radians
    BikeFrameX = 390, BikeFrameY = 420;
    double bike_frame_rotation = 0.62;
    double bike_frame_width = 0.0045;
    BikeFrameI =
        bike_i * (bike_frame_width * cos(bike_frame_rotation)) + bike_j * (bike_frame_width * sin(bike_frame_rotation));
    BikeFrameJ = rotate_90_degrees(BikeFrameI);
    if (pmot->flipped_bike) {
        BikeFrameJ = Vect2null - BikeFrameJ;
    }
    BikeFrameR = bike_center;

    // Convert bike position from elmameters to pixels
    BikeFrameIPixels = BikeFrameI * MetersToPixels;
    BikeFrameJPixels = BikeFrameJ * MetersToPixels;
    BikeFrameRPixels = BikeFrameR * MetersToPixels;

    // Draw susp1
    vect2 susp1_r = BikeFrameI * (365 - BikeFrameX) + BikeFrameJ * (BikeFrameY - 292) + BikeFrameR;
    render_affine(left_wheel_r, susp1_r, ppic, 0.06, pbike->psusp1, 0.05, 0.03, 0);

    // Draw susp2
    vect2 susp2_r = BikeFrameI * (370 - BikeFrameX) + BikeFrameJ * (BikeFrameY - 520) + BikeFrameR;
    render_affine(susp2_r, right_wheel_r, ppic, 0.06, pbike->psusp2, 0.0, 0.1, 0);

    // Draw qflag
    bool draw_flag = false;
    if (!Single && FlagTag) {
        if ((player1 && FlagTagAHasFlag) || (!player1 && !FlagTagAHasFlag)) {
            draw_flag = true;
        } else if (FlagTagImmunity) {
            // Flashing flag
            if ((int)(time * 30.0) % 2 != 0) {
                draw_flag = true;
            }
        }
    }
    vect2 flag_r1 = BikeFrameI * (607.0 - BikeFrameX) + BikeFrameJ * (BikeFrameY + 114.0 - 600.0) + BikeFrameR;
    vect2 flag_r2 = flag_r1 + (BikeFrameI * 356.0 + BikeFrameJ * 500.0) * 0.2;
    if (draw_flag) {
        render_affine(flag_r1, flag_r2, ppic, 0.2, Plgr->pflag, 0.0, 0.0, pmot->flipped_bike);
    }

    // Draw bike frame
    render_bike_part(ppic, pbike->pbike_part1, &BikeBox1);
    render_bike_part(ppic, pbike->pbike_part2, &BikeBox2);
    render_bike_part(ppic, pbike->pbike_part3, &BikeBox3);
    render_bike_part(ppic, pbike->pbike_part4, &BikeBox4);

    // Calculations to draw the kuski
    vect2 body_r = pmot->body_r - topleft_corner;
    vect2 hip_r = body_r + BikeFrameI * 75.0 + BikeFrameJ * (-47.0);
    vect2 shoulder_r = body_r + BikeFrameI * 47.0 + BikeFrameJ * 65.0; // Shoulder
    vect2 neck_r = body_r + BikeFrameI * 41.0 + BikeFrameJ * 70.0;
    vect2 foot_r = BikeFrameI * (346.0 - BikeFrameX) + BikeFrameJ * (BikeFrameY - 514.0) + BikeFrameR;

    // Calculate how to bend the knee based on the hip and foot positions
    vect2 p_knee;
    if (pmot->flipped_bike) {
        p_knee = circles_intersection(hip_r, foot_r, 0.51, 0.51);
    } else {
        p_knee = circles_intersection(foot_r, hip_r, 0.51, 0.51);
    }

    // Draw head
    int flipped = pmot->flipped_bike;
    render_rigidbody(pmot->head_r - topleft_corner, HeadRadius, pmot->bike.rotation, ppic, pbike->phead, flipped);

    // hand is located on the handlebars
    vect2 hand_r = susp1_r;
    // if we are volting
    if (arm_position > 0.0001) {
        // Invert the arm volt percentage to progress from 0->1
        arm_position = 1.0 - arm_position;
        // Left volt + facing left OR right volt + facing left -> Arm goes up
        int arm_goes_up = 1;
        if ((pmetadata->is_right_volt && !pmot->flipped_bike) || (!pmetadata->is_right_volt && pmot->flipped_bike)) {
            // Right volt + facing left OR left volt + facing right -> arm goes down
            arm_goes_up = 0;
        }
        double arm_rotation = 0.0;
        double arm_stretch = 0.1;
        if (arm_goes_up) {
            // Arm up
            double arm_apex_time = 0.25;
            double max_arm_rotation = 2.7;
            double max_arm_stretch = -0.3;
            if (arm_position < arm_apex_time) {
                // Move arm to head (25%)
                // arm_rotation (rotation) <- linear interpolation from 0 to max_arm_rotation
                // arm_stretch (length) <- linear interpolation from 1.0 to (1.0 + max_arm_stretch) = (1.0 to 0.7)
                arm_rotation = max_arm_rotation * arm_position / arm_apex_time;
                arm_stretch = max_arm_stretch * arm_position / arm_apex_time + 1.0;
            } else {
                // Move back (75%)
                // arm_rotation <- linear interpolation from max_arm_rotation to 0
                // arm_stretch (length) <- linear interpolation from (1.0 + max_arm_stretch) to 1.0 = (0.7 to 1.0)
                double mertek = 1.0 - (arm_position - arm_apex_time) / (1.0 - arm_apex_time);
                arm_rotation = max_arm_rotation * mertek;
                arm_stretch = max_arm_stretch * mertek + 1.0;
            }
        } else {
            // Arm down
            double arm_apex_time = 0.2;
            double max_arm_rotation = -1.6;
            double max_arm_stretch = 0.15;
            if (arm_position < arm_apex_time) {
                // Move arm down (20%)
                // arm_rotation (rotation) <- linear interpolation from 0 to max_arm_rotation
                // arm_stretch (length) <- linear interpolation from 1.0 to (1.0 + max_arm_stretch) = (1.0 to 1.15)
                arm_rotation = max_arm_rotation * arm_position / arm_apex_time;
                arm_stretch = max_arm_stretch * arm_position / arm_apex_time + 1.0;
            } else {
                // Move back (80%)
                // arm_rotation (rotation) <- linear interpolation from max_arm_rotation to 0
                // arm_stretch (length) <- linear interpolation from (1.0 + max_arm_stretch) to 1.0 = (1.15 to 1.0)
                double mertek = 1.0 - (arm_position - arm_apex_time) / (1.0 - arm_apex_time);
                arm_rotation = max_arm_rotation * mertek;
                arm_stretch = max_arm_stretch * mertek + 1.0;
            }
        }
        // If we are volting, let's rotate and stretch the arm out
        // Get the vector from shoulder->hand
        vect2 arm_r = hand_r - shoulder_r;
        // Rotate the vector
        if (!pmot->flipped_bike) {
            arm_r.rotate(-arm_rotation);
        } else {
            arm_r.rotate(arm_rotation);
        }
        // Stretch the vector
        arm_r = arm_r * arm_stretch;
        // Change the hand position to the new rotated and stretched relative location
        hand_r = shoulder_r + arm_r;
    }

    // Calculate how to bend the elbow based on shoulder and hand position
    double forarm_length = 0.3234;
    double up_arm_length = 0.3444 + 5E-17; // TODO why is the double value off by 1 bit? fixed
    vect2 elbow_r;
    if (pmot->flipped_bike) {
        elbow_r = circles_intersection(hand_r, shoulder_r, forarm_length, up_arm_length);
    } else {
        elbow_r = circles_intersection(shoulder_r, hand_r, up_arm_length, forarm_length);
    }

    // Draw the whole kuski (excluding head)
    render_affine(p_knee, hip_r, ppic, 0.14, pbike->pthigh, 0.03, 0.1, pmot->flipped_bike);
    render_affine(foot_r, p_knee, ppic, 0.21, pbike->pleg, 0.03, 0.03, pmot->flipped_bike);
    render_affine(hip_r, neck_r, ppic, 0.2, pbike->pbody, 0.1, 0.05, pmot->flipped_bike);
    render_affine(elbow_r, shoulder_r, ppic, 0.11, pbike->pup_arm, 0.08, 0.1, !pmot->flipped_bike);
    render_affine(hand_r, elbow_r, ppic, 0.076, pbike->pforarm, 0.08, 0.1, pmot->flipped_bike);

    // Disable squishing
    StretchEnabled = false;
    // Draw foreground wheels
    if (!left_wheel_in_background || !right_wheel_in_background) {
        if (pmot->flipped_bike) {
            // Remember way at the start we inverted the wheels? Let's undo that now
            vect2 tmpv = left_wheel_r;
            left_wheel_r = right_wheel_r;
            right_wheel_r = tmpv;
        }
        if (!left_wheel_in_background) {
            render_rigidbody(left_wheel_r, pmot->left_wheel.radius, pmot->left_wheel.rotation, ppic, pbike->pwheel,
                             false);
        }
        if (!right_wheel_in_background) {
            render_rigidbody(right_wheel_r, pmot->right_wheel.radius, pmot->right_wheel.rotation, ppic, pbike->pwheel,
                             false);
        }
    }
}
