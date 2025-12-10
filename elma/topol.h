#pragma once

#include "piclist.h"
#include "state.h"
#include "vekt2.h"
#include <cstdio>

class lgrfile;
struct motorst;
class polygon;

#define TOPOL_MAX_SPRITES 5000
#define TOPOL_MAX_SPRITES_STRING "5000"
#define TOPOL_MAX_OBJECTS 52
#define TOPOL_MAX_OBJECTS_MINUS_TWO_STRING "50"
#define TOPOL_MAX_VERTICES 5000
#define TOPOL_MAX_VERTICES_STRING "5000"
#define TOPOL_MAX_POLYGONS 300
#define TOPOL_MAX_POLYGONS_STRING "300"

#define LEVELNAME_LENGTH_LEGACY 14
#define LEVELNAME_LENGTH 50

extern char BestTime[30];

extern vect2 StartingPositionOffset;

enum ObjectType { TYPE_EXIT = 1, TYPE_FOOD = 2, TYPE_KILLER = 3, TYPE_START = 4 };

enum ObjectGravity {
    GRAVITY_NONE = 0,
    GRAVITY_UP = 1,
    GRAVITY_DOWN = 2,
    GRAVITY_LEFT = 3,
    GRAVITY_RIGHT = 4,
};

class object {
  public:
    vect2 r;                // Position in elmameters
    int canvas_x;           // Position in canvas pixels
    int canvas_y;           // Position in canvas pixels
    int minimap_canvas_x;   // Position in canvas minimap pixels
    int minimap_canvas_y;   // Position in canvas minimap pixels
    ObjectType type;        // Object type (End, Food, Killer, Start)
    ObjectGravity gravity;  // Food gravity
    int animation;          // Food animation, 0-8
    int active;             // 1 unless Food collected, then 0
    int floating_phase_int; // Random floating up and down phase, 0-999 // TODO unused, can delete
    double floating_phase;  // Random up and down phase, -Pi to Pi

    object(double x, double y, ObjectType type);
    object(FILE* h, int version);
    void render();
    void save(FILE* h);
    double checksum();
};

/* Represents a picture, or mask/texture combo */
class sprite {
  public:
    char picture_name[10]; // Picture name
    char texture_name[10]; // Texture name
    char mask_name[10];    // Mask name
    vect2 r;               // Position
    double editor_width;   // Width (for editor)
    double editor_height;  // Height (for editor)
    int distance;          // Distance
    LgrClipping clipping;  // Clipping

    sprite(double x, double y, char* picturename, char* texture_name, char* mask_name);
    sprite(FILE* h);
    void render();
    void save(FILE* h);
    double checksum();
};

class topol {
    double checksum(bool check_sprites);

  public:
    int level_id;                          // Level ID
    bool topology_errors;                  // true if topo errors
    bool locked;                           // true if locked level. TODO - deprecate this feature
    polygon* polygons[TOPOL_MAX_POLYGONS]; // Polygons
    object* objects[TOPOL_MAX_OBJECTS];    // Objects
    sprite* sprites[TOPOL_MAX_SPRITES];    // Pictures/Textures
    char levelname[LEVELNAME_LENGTH + 1];  // Level description
    char lgrname[16];                      // Lgr name
    char foreground_name[10];              // Foreground texture name
    char background_name[10];              // Background texture name
    topten_set toptens;                    // Top Ten
    int topten_file_offset;                // .lev file offset to top ten. 0 for internals
    bool objects_flipped;                  // true while in-game (objects y are flipped)

    topol();
    void load_external(const char* filename);
    void load_internal(const char* filename);
    topol(const char* filename);
    ~topol();
    polygon* get_closest_vertex(double x, double y, int* pv, double* pdistance = nullptr, polygon* skip = nullptr);
    object* get_closest_object(double x, double y, double* pdistance = nullptr);
    sprite* get_closest_sprite(double x, double y, double* pdistance = nullptr);
    void save(const char* filename, bool skip_topology_check = false);
    void save_topten(const char* filename);
    void render();
    bool is_sky(polygon* ppoly, vect2* pr);
    void get_min_max(double* px1, double* py1, double* px2, double* py2, bool check_objects_and_sprites);

    bool discard_missing_lgr_assets(lgrfile* plgr);
    int activate_objects(motorst* pmot);
    void sort_objects();
    void flip_objects();
    void unflip_objects();
    object* get_object(int index);
};

char* get_internal_levelname(int level);

int access_topol(const char* filename);
int get_internal_index(const char* filename);
void load_best_time(const char* filename, bool single);