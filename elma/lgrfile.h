#pragma once

#include "piclist.h"
#include "all.h"

class anim;
class affine_pic;
class pic8;
class piclist;
class grass;
class ddpal;

#define LGR_PICTURE_MAX_LENGTH 60000

/* Represents a the coordinates of a affine_pic of the bike */
struct bike_box {
    int x1;
    int y1;
    int x2;
    int y2;
};

/* Represents a Picture in the lgr file */
struct picture {
    char name[10];                  // Name
    int default_distance;           // Default distance
    LgrClipping default_clipping;   // Default clipping
    int width;                      // Width
    int height;                     // Height
    unsigned char* compressed_data; // Compressed pic
};

/* Represents a Texture in the lgr file */
struct texture {
    char name[10];                // Name
    pic8* ppic;                   // Horizontally tiled to >640 pixels
    int default_distance;         // Default distance
    LgrClipping default_clipping; // Default clipping
    bool is_qgrass;               // true if QGRASS
    int original_width;           // Original width before horizontal tiling
};

/* Encoding scheme for masks */
enum MaskEncoding {
    MASK_ENCODING_TRANSPARENT = 0, // Transparent mask pixels
    MASK_ENCODING_SOLID = 1,       // Solid mask pixels
    MASK_ENCODING_END_OF_LINE = 2, // End of pixel row
};

/* Represents one unit of mask data in the lgr file */
struct mask_datum {
    int length;        // Length of current pattern (0 for EOL)
    MaskEncoding type; // Current pattern type
};

/* Represents a Mask in the lgr file */
struct mask {
    char name[10];               // Name
    int width;                   // Width
    int height;                  // Height
    mask_datum* compressed_data; // Compressed mask
};

/* Struct containing all the bike images. */
struct bike_pictures {
    affine_pic* pbike_part1; // Bike part 1
    affine_pic* pbike_part2; // Bike part 2
    affine_pic* pbike_part3; // Bike part 3
    affine_pic* pbike_part4; // Bike part 4
    affine_pic* pbody;       // Body
    affine_pic* pthigh;      // Thigh
    affine_pic* pleg;        // Leg
    affine_pic* pwheel;      // Wheel
    affine_pic* psusp1;      // Susp1
    affine_pic* psusp2;      // Susp2
    affine_pic* pforarm;     // Forearm
    affine_pic* pup_arm;     // Arm
    affine_pic* phead;       // Head
};

/* Lgr file
 * Properties are static except for the following:
 * Current level properties are modified every time a level is loaded
 * Editor properties change in the editor */
#define LGR_MAX_PICTURES 1000
#define LGR_MAX_MASKS 200
#define LGR_MAX_TEXTURES 100
#define LGR_QFOOD_ARRAY_SIZE 20
#define LGR_QFOOD_MAX 9
class lgrfile {
  public:
    int picture_count;                                         // Number of pictures
    picture pictures[LGR_MAX_PICTURES];                        // Pictures
    int mask_count;                                            // Number of masks
    mask masks[LGR_MAX_MASKS];                                 // Masks
    int texture_count;                                         // Number of textures
    texture textures[LGR_MAX_TEXTURES];                        // Textures
    bool has_grass;                                            // true if has >=2 QUP_/QDOWN_ and QGRASS
    grass* pgrass;                                             // List of QUP_/QDOWN_ images
    unsigned char* palette;                                    // Char palette
    ddpal* dd_palette;                                         // DirectDraw palette
    unsigned char* timer_palette_map;                          // Timer palette mapper
    bike_pictures bike1;                                       // Bike1 images
    bike_pictures bike2;                                       // Bike1 images
    affine_pic* pflag;                                         // QFLAG
    anim* pkiller;                                             // QKILLER
    anim* pexit;                                               // QEXIT
    int food_anim_count;                                       // Number of qfood
    anim* foods[LGR_QFOOD_ARRAY_SIZE];                         // qfood
    pic8* pframe;                                              // QFRAME
    pic8* pbackground;                                         // Curlev's default texture, horizontally tiled
    pic8* pforeground;                                         // Curlev's default texture, horizontally tiled
    int background_original_width;                             // Curlev's texture's original width
    int foreground_original_width;                             // Curlev's texture's original width
    char foreground_name[10];                                  // Current level's default texture name
    char background_name[10];                                  // Current level's default texture name
    unsigned char minimap_foreground_palette_id[SCREEN_WIDTH]; // QCOLORS foreground
    unsigned char minimap_background_palette_id[SCREEN_WIDTH]; // QCOLORS backgroud
    unsigned char minimap_bike1_palette_id;                    // QCOLORS bike A
    unsigned char minimap_bike2_palette_id;                    // QCOLORS bike B
    unsigned char minimap_border_palette_id;                   // QCOLORS border
    unsigned char minimap_exit_palette_id[3];                  // QCOLORS exit
    unsigned char minimap_food_palette_id;                     // QCOLORS food
    unsigned char minimap_killer_palette_id[3];                // QCOLORS killer
    char selected_picture_name[10];                            // Selected picture name in Editor
    char selected_mask_name[10];                               // Selected mask name in Editor
    char selected_texture_name[10];                            // Selected texture name in Editor

    lgrfile(const char* lgrname);
    ~lgrfile();
    void add_picture(pic8* ppic, piclist* ppiclist, int index);
    void add_texture(pic8* ppic, piclist* ppiclist, int index);
    void add_mask(pic8* ppic, piclist* ppiclist, int index);
    void reload_default_textures();
    int get_picture_index(const char* name);
    int get_mask_index(const char* name);
    int get_texture_index(const char* name);

  private:
    void chop_bike(pic8* pbike, bike_pictures* pbp);
};

void load_lgr_file(const char* lgrname);

extern lgrfile* Plgr;
extern bike_box BikeBox1;
extern bike_box BikeBox2;
extern bike_box BikeBox3;
extern bike_box BikeBox4;
