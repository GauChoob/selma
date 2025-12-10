#include "topol.h"
#include "adatok.h"
#include "besttime.h"
#include "dialog.h"
#include "display.h"
#include "ed_check.h"
#include "edittolt.h"
#include "edituj.h"
#include "gyuru.h"
#include "kozos.h"
#include "lgrfile.h"
#include "load.h"
#include "piclist.h"
#include "qopen.h"
#include "w_v.h"
#include "all.h"

// Topology aka level class

#define TOPOL_MAX_DESC_LENGTH 30
#define TOPOL_DEFAULT_SPRITE_WIDTH 20.0

#define TOPOL_TOP_TEN_MAGIC_NUMBER_START 6754362
#define TOPOL_TOP_TEN_MAGIC_NUMBER_END 8674642

static char InternalLevelNames[TOTAL_LEVEL_COUNT][TOPOL_MAX_DESC_LENGTH + 2];
static char FgetsBuffer[100];
static bool InternalLevelNamesLoaded = false;

#define INTERNALS_LGR_FILENAMES_MAX_LENGTH 110
static char* InternalsLgrFilenames[INTERNALS_LGR_FILENAMES_MAX_LENGTH];

char BestTime[30];

#define CHECKSUM_MULTIPLIER 3247.764325643

static char InternalFilenames[MAX_LEVEL_COUNT + 2][14] = {
    "nulla.leb",   "a01.leb",   "a02.leb",    "a03.leb",    "a04.leb",      "a05.leb", "a06.leb",
    "a07.leb",     "ujtag.leb", "a08.leb",    "a09.leb",    "ujgrav.leb",   "a10.leb", "a11.leb",
    "a12.leb",     "a13.leb",   "a14.leb",    "a15.leb",    "a16.leb",      "a17.leb", "ujupdown.leb",
    "a18.leb",     "a19.leb",   "a20.leb",    "a21.leb",    "a22.leb",      "a23.leb", "a24.leb",
    "a25.leb",     "a26.leb",   "ujkomb.leb", "a27.leb",    "ujtolcs.leb",  "a28.leb", "ujzuhan.leb",
    "a29.leb",     "a30.leb",   "a31.leb",    "a32.leb",    "ujvissza.leb", "a33.leb", "a34.leb",
    "a35.leb",     "a36.leb",   "a37.leb",    "ujcsab.leb", "Mate.leb",     "a38.leb", "ujdownhi.leb",
    "ujcsomo.leb", "a39.leb",   "a40.leb",    "a41.leb",    "ujhook.leb",   "a42.leb", "visit.leb",
    "a04.leb",     "a05.leb",   "a06.leb",    "a07.leb",    "a08.leb",      "a09.leb", "a10.leb"};

// Get the description of an internal level
char* get_internal_levelname(int level) {
    // Init the array of descriptions if not yet inited
    if (!InternalLevelNamesLoaded) {
        InternalLevelNamesLoaded = true;
        FILE* h = qopen("desclist.txt", "rt");
        if (!h) {
            internal_error("desclist.txt not found!");
        }
        for (int i = 0; i < TOTAL_LEVEL_COUNT; i++) {
            // Get one line from desclist.txt
            if (fgets(FgetsBuffer, 100, h) == nullptr) {
                internal_error("Failed to read desclist.txt");
            }
            if (strchr(FgetsBuffer, '\n')) {
                strchr(FgetsBuffer, '\n')[0] = 0;
            }
            if (strlen(FgetsBuffer) >= TOPOL_MAX_DESC_LENGTH) {
                internal_error("desclist.txt too long!");
            }
            strcpy(InternalLevelNames[i], FgetsBuffer);
        }
        qclose(h);
    }
    if (level < 0 || level >= TOTAL_LEVEL_COUNT) {
        internal_error("get_internal_levelname out of bounds");
    }
    return InternalLevelNames[level];
}

// Object class
object::object(double x, double y, ObjectType type_p) {
    r.x = x;
    r.y = y;
    gravity = GRAVITY_NONE;
    animation = 0;
    type = type_p;
}

static const double LetterKIntersectionPoint = -0.15 + 0.3 * (0.07 / 0.37);

// Render object in editor
void object::render() {
    // Draw a circle approximated by 16 slices
    int slices = 16;
    double radius = 0.4;

    double slice_angle = 2.0 * Pi / slices;
    for (int i = 0; i < slices; i++) {
        double angle1 = i * slice_angle;
        double angle2 = (i + 1) * slice_angle;
        vect2 r1(radius * sin(angle1), radius * cos(angle1));
        vect2 r2(radius * sin(angle2), radius * cos(angle2));
        render_line(r + r1, r + r2, false);
    }

    // Draw an X in the middle
    double length = 0.02;
    render_line(r + vect2(-length, -length), r + vect2(length, length), false);
    render_line(r + vect2(length, -length), r + vect2(-length, length), false);

    // Draw the letter
    if (type == TYPE_EXIT) {
        // E
        render_line(r + vect2(-0.15, 0.3), r + vect2(-0.15, -0.3), false);
        render_line(r + vect2(-0.15, 0.3), r + vect2(0.15, 0.3), false);
        render_line(r + vect2(-0.15, -0.3), r + vect2(0.15, -0.3), false);
        render_line(r + vect2(-0.15, 0.0), r + vect2(0.1, 0.0), false);
        return;
    }
    if (type == TYPE_FOOD) {
        // A
        render_line(r + vect2(-0.15, 0.3), r + vect2(-0.15, -0.3), false);
        render_line(r + vect2(-0.15, -0.3), r + vect2(0.15, -0.3), false);
        render_line(r + vect2(-0.15, 0.0), r + vect2(0.1, 0.0), false);
        return;
    }
    if (type == TYPE_START) {
        // S
        render_line(r + vect2(0.15, 0.3), r + vect2(0.15, 0.0), false);
        render_line(r + vect2(-0.15, -0.3), r + vect2(-0.15, 0.0), false);
        render_line(r + vect2(-0.15, 0.3), r + vect2(0.15, 0.3), false);
        render_line(r + vect2(-0.15, -0.3), r + vect2(0.15, -0.3), false);
        render_line(r + vect2(-0.15, 0.0), r + vect2(0.15, 0.0), false);
        return;
    }
    if (type == TYPE_KILLER) {
        // K
        render_line(r + vect2(-0.15, 0.3), r + vect2(-0.15, -0.3), false);
        render_line(r + vect2(-0.15, 0.07), r + vect2(0.15, -0.3), false);
        render_line(r + vect2(LetterKIntersectionPoint, 0.0), r + vect2(0.15, 0.3), false); // Bottom-right leg
        return;
    }
    internal_error("object::render illegal type");
}

// Load from file
object::object(FILE* h, int version) {
    if (fread(&r.x, 1, sizeof(r.x), h) != sizeof(r.x)) {
        internal_error("object::object failed to read from file!");
    }
    if (fread(&r.y, 1, sizeof(r.y), h) != sizeof(r.y)) {
        internal_error("object::object failed to read from file!");
    }
    if (fread(&type, 1, sizeof(type), h) != sizeof(type)) {
        internal_error("object::object failed to read from file!");
    }
    gravity = GRAVITY_NONE;
    if (version >= 9) {
        if (fread(&gravity, 1, sizeof(gravity), h) != sizeof(gravity)) {
            internal_error("object::object failed to read from file!");
        }
    }
    animation = 0;
    if (version >= 11) {
        if (fread(&animation, 1, sizeof(animation), h) != sizeof(animation)) {
            internal_error("object::object failed to read from file!");
        }
    }
    if (animation < 0 || animation > LGR_QFOOD_MAX - 1) {
        internal_error("object::object animation out of range!");
    }
}

// Save to file
void object::save(FILE* h) {
    if (fwrite(&r.x, 1, sizeof(r.x), h) != sizeof(r.x)) {
        internal_error("object::save failed to write to file!");
    }
    if (fwrite(&r.y, 1, sizeof(r.y), h) != sizeof(r.y)) {
        internal_error("object::save failed to write to file!");
    }
    if (fwrite(&type, 1, sizeof(type), h) != sizeof(type)) {
        internal_error("object::save failed to write to file!");
    }
    if (fwrite(&gravity, 1, sizeof(gravity), h) != sizeof(gravity)) {
        internal_error("object::save failed to write to file!");
    }
    if (fwrite(&animation, 1, sizeof(animation), h) != sizeof(animation)) {
        internal_error("object::save failed to write to file!");
    }
}

// Get object checksum
double object::checksum() {
    double sum = 0;
    sum += r.x;
    sum += r.y;
    sum += type;
    return sum;
}

// Load a sprite (picture/mask/texture) from provided data
sprite::sprite(double x, double y, char* picturename_p, char* texture_name_p, char* mask_name_p) {
    if (!Plgr) {
        internal_error("sprite::sprite !Plgr");
    }
    r = vect2(x, y);
    if (strlen(picturename_p) > 8 || strlen(mask_name_p) > 8 || strlen(texture_name_p) > 8) {
        internal_error("sprite::sprite strlen > 8");
    }
    strcpy(picture_name, picturename_p);
    strcpy(texture_name, texture_name_p);
    strcpy(mask_name, mask_name_p);

    // Default data
    distance = 100;
    clipping = CLIP_UNCLIPPED;
    editor_width = PixelsToMeters * TOPOL_DEFAULT_SPRITE_WIDTH;
    editor_height = PixelsToMeters * TOPOL_DEFAULT_SPRITE_WIDTH;

    // Load default image data
    if (picture_name[0] && (mask_name[0] || texture_name[0])) {
        internal_error("sp::sp too many names!");
    }
    if (picture_name[0]) {
        int index = Plgr->get_picture_index(picture_name);
        if (index < 0) {
            picture_name[0] = 0;
        } else {
            editor_width = Plgr->pictures[index].width;
            editor_height = Plgr->pictures[index].height;
            editor_width *= PixelsToMeters;
            editor_height *= PixelsToMeters;
            distance = Plgr->pictures[index].default_distance;
            clipping = Plgr->pictures[index].default_clipping;
        }
        return;
    }
    if (mask_name[0]) {
        int index = Plgr->get_mask_index(mask_name);
        if (index < 0) {
            mask_name[0] = 0;
        } else {
            editor_width = Plgr->masks[index].width;
            editor_height = Plgr->masks[index].height;
            editor_width *= PixelsToMeters;
            editor_height *= PixelsToMeters;
        }
    }
    if (texture_name[0]) {
        int index = Plgr->get_texture_index(texture_name);
        if (index < 0) {
            texture_name[0] = 0;
        } else {
            distance = Plgr->textures[index].default_distance;
            clipping = Plgr->textures[index].default_clipping;
        }
    }
}

// Render a box representing the sprite into the internal editor
void sprite::render() {
    render_line(r, r + vect2(editor_width, 0.0), false);
    render_line(r, r + vect2(0.0, editor_height), false);
    vect2 r1(editor_width + r.x, r.y + editor_height);
    render_line(r1, r1 - vect2(editor_width, 0.0), false);
    render_line(r1, r1 - vect2(0.0, editor_height), false);
}

// Load a sprite (picture/mask/texture) from provided file
sprite::sprite(FILE* h) {
    if (fread(&picture_name, 1, sizeof(picture_name), h) != sizeof(picture_name)) {
        internal_error("sprite::sprite failed to read from file!");
    }
    texture_name[0] = 0;
    if (fread(&texture_name, 1, sizeof(texture_name), h) != sizeof(texture_name)) {
        internal_error("sprite::sprite failed to read from file!");
    }
    mask_name[0] = 0;
    if (fread(&mask_name, 1, sizeof(mask_name), h) != sizeof(mask_name)) {
        internal_error("sprite::sprite failed to read from file!");
    }
    if (fread(&r.x, 1, sizeof(r.x), h) != sizeof(r.x)) {
        internal_error("sprite::sprite failed to read from file!");
    }
    if (fread(&r.y, 1, sizeof(r.y), h) != sizeof(r.y)) {
        internal_error("sprite::sprite failed to read from file!");
    }
    if (fread(&distance, 1, sizeof(distance), h) != sizeof(distance)) {
        internal_error("sprite::sprite failed to read from file!");
    }
    if (fread(&clipping, 1, sizeof(clipping), h) != sizeof(clipping)) {
        internal_error("sprite::sprite failed to read from file!");
    }
}

// Save a sprite
void sprite::save(FILE* h) {
    if (fwrite(&picture_name, 1, sizeof(picture_name), h) != sizeof(picture_name)) {
        internal_error("sprite::save failed to write to file!");
    }
    if (fwrite(&texture_name, 1, sizeof(texture_name), h) != sizeof(texture_name)) {
        internal_error("sprite::save failed to write to file!");
    }
    if (fwrite(&mask_name, 1, sizeof(mask_name), h) != sizeof(mask_name)) {
        internal_error("sprite::save failed to write to file!");
    }
    if (fwrite(&r.x, 1, sizeof(r.x), h) != sizeof(r.x)) {
        internal_error("sprite::save failed to write to file!");
    }
    if (fwrite(&r.y, 1, sizeof(r.y), h) != sizeof(r.y)) {
        internal_error("sprite::save failed to write to file!");
    }
    if (fwrite(&distance, 1, sizeof(distance), h) != sizeof(distance)) {
        internal_error("sprite::save failed to write to file!");
    }
    if (fwrite(&clipping, 1, sizeof(clipping), h) != sizeof(clipping)) {
        internal_error("sprite::save failed to write to file!");
    }
}

// Return sprite checksum
double sprite::checksum() {
    double sum = 0;
    sum += r.x;
    sum += r.y;
    return sum;
}

// Create a default level
topol::topol() {
    level_id = 0;
    objects_flipped = false;
    topology_errors = false;
    locked = false;
    topten_file_offset = 0;
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        polygons[i] = nullptr;
    }
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        objects[i] = nullptr;
    }
    for (int i = 0; i < TOPOL_MAX_SPRITES; i++) {
        sprites[i] = nullptr;
    }
    memset(&toptens, 0, sizeof(toptens));

    polygons[0] = new polygon();
    objects[0] = new object(-2, 0.5, TYPE_EXIT);
    objects[1] = new object(2, 0.5, TYPE_START);
    strcpy(levelname, "Unnamed");
    strcpy(lgrname, "DEFAULT");
    strcpy(foreground_name, "ground");
    strcpy(background_name, "sky");
}

topol::~topol() {
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        if (polygons[i]) {
            delete polygons[i];
        }
        polygons[i] = nullptr;
    }
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        if (objects[i]) {
            delete objects[i];
        }
        objects[i] = nullptr;
    }
    for (int i = 0; i < TOPOL_MAX_SPRITES; i++) {
        if (sprites[i]) {
            delete sprites[i];
        }
        sprites[i] = nullptr;
    }
}

// Delete sprites that don't have a corresponding asset in the lgr. Return 1 if assets deleted
// Also prevent foreground and background from being the same
bool topol::discard_missing_lgr_assets(lgrfile* plgr) {
    // Loop through all sprites
    bool sprites_deleted = false;
    for (int i = 0; i < TOPOL_MAX_SPRITES; i++) {
        sprite* psprite = sprites[i];
        if (!psprite) {
            continue;
        }
        // Set default size of asset for rendering purposes
        psprite->editor_width = PixelsToMeters * TOPOL_DEFAULT_SPRITE_WIDTH;
        psprite->editor_height = PixelsToMeters * TOPOL_DEFAULT_SPRITE_WIDTH;
        if (psprite->picture_name[0] && (psprite->mask_name[0] || psprite->texture_name[0])) {
            internal_error("discard_missing_lgr_assets too many names!");
        }
        // Delete any sprite not existing in lgr, and also set the size of the asset
        if (psprite->picture_name[0]) {
            int index = plgr->get_picture_index(psprite->picture_name);
            if (index < 0) {
                psprite->picture_name[0] = 0;
                delete sprites[i];
                sprites[i] = nullptr;
                sprites_deleted = true;
            } else {
                psprite->editor_width = plgr->pictures[index].width;
                psprite->editor_height = plgr->pictures[index].height;
                psprite->editor_width *= PixelsToMeters;
                psprite->editor_height *= PixelsToMeters;
            }
            continue;
        }
        if (psprite->mask_name[0]) {
            int index = plgr->get_mask_index(psprite->mask_name);
            if (index < 0) {
                psprite->mask_name[0] = 0;
                delete sprites[i];
                sprites[i] = nullptr;
                sprites_deleted = true;
            } else {
                psprite->editor_width = plgr->masks[index].width;
                psprite->editor_height = plgr->masks[index].height;
                psprite->editor_width *= PixelsToMeters;
                psprite->editor_height *= PixelsToMeters;
            }
        }
        if (psprite->texture_name[0]) {
            int index = plgr->get_texture_index(psprite->texture_name);
            if (index < 0) {
                psprite->texture_name[0] = 0;
                delete sprites[i];
                sprites[i] = nullptr;
                sprites_deleted = true;
            }
        }
    }

    // Not a very efficient way of removing unused sprites, but I guess it doesn't happen often
    bool assets_shifted;
    do {
        assets_shifted = false;
        for (int i = 0; i < TOPOL_MAX_SPRITES - 1; i++) {
            if (sprites[i] == nullptr && sprites[i + 1] != nullptr) {
                sprites[i] = sprites[i + 1];
                sprites[i + 1] = nullptr;
                assets_shifted = true;
            }
        }
    } while (assets_shifted);

    // Disallow identical foreground/background textures
    if (strcmpi(Ptop->foreground_name, Ptop->background_name) == 0) {
        Ptop->background_name[0] = 0;
    }
    // Erase missing texture names
    if (Plgr->get_texture_index(Ptop->foreground_name) < 0) {
        Ptop->foreground_name[0] = 0;
    }
    if (Plgr->get_texture_index(Ptop->background_name) < 0) {
        Ptop->background_name[0] = 0;
    }

    // If we have missing/invalid texture name, replace the name with a texture from the list
    // We grab the lowest index texture where foreground_name != background_name
    if (Plgr->texture_count < 2) {
        internal_error("discard_missing_lgr_assets not enough textures!");
    }
    if (Ptop->foreground_name[0] == 0) {
        if (strcmpi(Ptop->background_name, Plgr->textures[0].name) != 0) {
            strcpy(Ptop->foreground_name, Plgr->textures[0].name);
        } else {
            strcpy(Ptop->foreground_name, Plgr->textures[1].name);
        }
    }
    if (Ptop->background_name[0] == 0) {
        if (strcmpi(Ptop->foreground_name, Plgr->textures[0].name) != 0) {
            strcpy(Ptop->background_name, Plgr->textures[0].name);
        } else {
            strcpy(Ptop->background_name, Plgr->textures[1].name);
        }
    }
    return sprites_deleted;
}

// Gets the closest vertex to the point x, y for the internal editor
// Return the closest vertex if it is within 10 pixels in distance
// You can choose a polygon to exclude
polygon* topol::get_closest_vertex(double x, double y, int* pv, double* pdistance, polygon* skip) {
    if (pdistance) {
        *pdistance = 1000000000.0;
    }

    double distance = 1000000.0;
    polygon* ppoly = nullptr;
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        if (polygons[i] && polygons[i] != skip) {
            // Ignore polygons that aren't rendered
            if ((polygons[i]->is_grass == 0 || DisplayGrassPolygons) && (polygons[i]->is_grass || DisplayPolygons)) {
                int new_v;
                double new_distance = polygons[i]->get_closest_vertex(x, y, &new_v);
                if (new_distance < distance) {
                    distance = new_distance;
                    *pv = new_v;
                    ppoly = polygons[i];
                }
            }
        }
    }
    if (distance > get_10_pixels_in_meters()) {
        *pv = 0;
        return nullptr;
    }
    if (pdistance) {
        *pdistance = distance;
    }
    return ppoly;
}

// Gets the closest object to the point x, y for the internal editor
// Return the closest object if it is within 10 pixels in distance
object* topol::get_closest_object(double x, double y, double* pdistance) {
    if (pdistance) {
        *pdistance = 1000000000.0;
    }

    double distance = 1000000.0;
    object* pobj = nullptr;
    vect2 r(x, y);
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        if (objects[i]) {
            double new_distance = abs(objects[i]->r - r);
            if (new_distance < distance) {
                distance = new_distance;
                pobj = objects[i];
            }
        }
    }
    if (distance > get_10_pixels_in_meters()) {
        return nullptr;
    }
    if (pdistance) {
        *pdistance = distance;
    }
    return pobj;
}

// Gets the closest sprite to the point x, y for the internal editor
// Return the closest sprite if it is within 10 pixels in distance
sprite* topol::get_closest_sprite(double x, double y, double* pdistance) {
    if (pdistance) {
        *pdistance = 1000000000.0;
    }

    double distance = 1000000.0;
    sprite* psprite = nullptr;
    vect2 r(x, y);
    for (int i = 0; i < TOPOL_MAX_SPRITES; i++) {
        if (DisplayObjects && sprites[i]) {
            double new_distance = abs(sprites[i]->r - r);
            if (new_distance < distance) {
                distance = new_distance;
                psprite = sprites[i];
            }
        }
    }
    if (distance > get_10_pixels_in_meters()) {
        return nullptr;
    }
    if (pdistance) {
        *pdistance = distance;
    }
    return psprite;
}

// Render the internal editor
void topol::render() {
    // Draw all the polygons, respecting view options
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        if (polygons[i]) {
            if (polygons[i]->is_grass) {
                if (DisplayGrassPolygons) {
                    polygons[i]->render_outline();
                }
            } else {
                if (DisplayPolygons) {
                    polygons[i]->render_outline();
                }
            }
        }
    }
    // Draw all the objects
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        if (objects[i]) {
            objects[i]->render();
        }
    }
    // Draw all the sprites, respecting view options
    for (int i = 0; i < TOPOL_MAX_SPRITES; i++) {
        if (sprites[i]) {
            if (DisplayObjects) {
                sprites[i]->render();
            }
        }
    }
}

// Check to see whether a polygon or point is within sky (1) or ground (0)
bool topol::is_sky(polygon* ppoly, vect2* pr) {
    if ((ppoly && pr) || (!ppoly && !pr)) {
        internal_error("topol::is_sky only one parameter may be used!");
    }

    // Grab the first vertex of polygon or just take the input point
    vect2 r;
    if (ppoly) {
        r = ppoly->vertices[0];
    } else {
        r = *pr;
    }

    // See how many times a line drawn from here to outside of the map will intersect
    vect2 v = vect2(27654.475374565578, 37850.5364775); // TODO this point is not guaranteed to be OOB...
    int intersections = 0;
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        if (polygons[i] && !polygons[i]->is_grass && polygons[i] != ppoly) {
            intersections += polygons[i]->count_intersections(r, v);
        }
    }
    // Based on even/odd number of intersections we can tell if it is ground or sky
    if (intersections % 2) {
        return true;
    } else {
        return false;
    }
}

// Gets the internal level index 1-55, or 0 if the provided filename is not an internal level
int get_internal_index(const char* filename) {
    // OBJDIFF: moderate - a few differences
    // QWQUU
    int check = strnicmp(filename, "QWQUU", 5);
    if (check != 0) {
        return 0;
    }

    // 001
    int val = 0;
    for (int i = 0; i < 3; i++) {
        int c = filename[5 + i] - '0';
        if (c < 0 || c > 9) {
            return 0;
        }
        val = val * 10 + c;
    }

    // .lev
    if (strcmpi(&filename[8], ".lev") != 0) {
        return 0;
    }

    if (val <= TotalLevelCount) {
        return val;
    }
    return 0;
}

// return 0 if level exists
int access_topol(const char* filename) {
    if (get_internal_index(filename) > 0) {
        // Internals always exist
        return 0;
    }
    char tmp[30];
    sprintf(tmp, "lev\\%s", filename);
    return access(tmp, 0);
}

// Store the best time of the level to display while doing a run
void load_best_time(const char* filename, bool single) {
    if (strlen(filename) > 20) {
        internal_error("load_best_time strlen(filename) > 20");
    }
    // Get the topten table
    topten_set* ptopten_set;
    int internal_index = get_internal_index(filename);
    if (internal_index > 0) {
        // Internal level
        internal_index -= 1;
        if (internal_index >= TotalLevelCount) {
            internal_error("load_best_time internal_index >= TotalLevelCount");
        }
        ptopten_set = &State->toptens[internal_index];
    } else {
        // External level
        if (!Ptop) {
            internal_error("load_best_time !Ptop");
        }
        ptopten_set = &Ptop->toptens;
    }
    topten* ptopten = &ptopten_set->single;
    if (!single) {
        ptopten = &ptopten_set->multi;
    }

    // Write the best time or null string if no best time
    if (ptopten->timecount > 0) {
        centiseconds_to_string(ptopten->times[0], BestTime, false);
    } else {
        BestTime[0] = 0;
    }
}

static char* InternalsLgrFilenamesBuffer;
static char StrlwrBuffer[50];

// Generate a list of lgrs to load for internal levels
static void load_internal_lgr_filenames() {
    // Create a list of pointers
    if (TotalLevelCount > INTERNALS_LGR_FILENAMES_MAX_LENGTH - 5) {
        internal_error("TotalLevelCount > INTERNALS_LGR_FILENAMES_MAX_LENGTH - 5");
    }
    memset(InternalsLgrFilenames, 0, sizeof(InternalsLgrFilenames));
    // Create a text buffer
    InternalsLgrFilenamesBuffer = new char[(TotalLevelCount + 2) * 10];
    if (!InternalsLgrFilenamesBuffer) {
        internal_error("memory");
    }
    // Make sure InternalsLgrFilenames points to the text buffer, and make the lgr for all the levels "default"
    for (int i = 1; i <= TotalLevelCount; i++) {
        InternalsLgrFilenames[i] =
            &InternalsLgrFilenamesBuffer[(i - 1) * 10]; // OBJDIFF: insignificant - registers swapped
        strcpy(&InternalsLgrFilenamesBuffer[(i - 1) * 10], "default");
    }

    // Try to load lgrlist.txt to override default.lgr
    FILE* h = fopen("lgr\\lgrlist.txt", "rt");
    if (!h) {
        return;
    }

    while (true) {
        // Read each row from lgrlist.txt
        if (!fgets(FgetsBuffer, 40, h)) {
            fclose(h);
            return;
        }
        // Parse the line as NUMBER LGR
        // e.g. 10 fancy.lgr
        int internal_index = 0;
        int matches = sscanf(FgetsBuffer, "%d%s", &internal_index, StrlwrBuffer);
        if (matches == 2 && internal_index >= 1 && internal_index <= TotalLevelCount) {
            strlwr(StrlwrBuffer);
            if (strstr(StrlwrBuffer, ".lgr")) {
                strstr(StrlwrBuffer, ".lgr")[0] = 0;
                char* lgr_filename = StrlwrBuffer;
                while (*lgr_filename == ' ' || *lgr_filename == '\t') {
                    lgr_filename += 1;
                }
                if (strlen(lgr_filename) <= 8 && strlen(lgr_filename) >= 1) {
                    // Store lgr name if valid into the table
                    strcpy(InternalsLgrFilenames[internal_index], lgr_filename);
                }
            }
        }
    }
}

// Decrypt external topten table
static int read_encrypted(void* buffer, int length, FILE* h) {
    if (fread(buffer, 1, length, h) != (unsigned int)length) {
        return 0;
    }
    unsigned char* pc = (unsigned char*)buffer;
    short a = 21, b = 9783, c = 3389;

    for (int i = 0; i < length; i++) {
        pc[i] ^= a;
        a %= c;
        b += a * c;
        a = 31 * b + c;
    }
    return 1;
}

// Write external topten table
static int write_encrypted(void* buffer, int length, FILE* h) {
    unsigned char* pc = (unsigned char*)buffer;
    short a = 21, b = 9783, c = 3389;
    for (int i = 0; i < length; i++) {
        pc[i] ^= a;
        a %= c;
        b += a * c;
        a = 31 * b + c;
    }
    if (fwrite(buffer, 1, length, h) != (unsigned int)length) {
        return 0;
    }
    a = 21;
    b = 9783;
    c = 3389;

    for (int i = 0; i < length; i++) {
        pc[i] ^= a;
        a %= c;
        b += a * c;
        a = 31 * b + c;
    }
    return 1;
}

// Generate random level ID
// Upper 16 bits are random
// Lower 16 bits are a hashed checksum
static int generate_level_id(double checksum) {
    srand(clock());
    unsigned int random = random_range(6542);
    random *= random_range(7042);
    random += random_range(4542);
    random *= random_range(3042);
    random *= random_range(3742);
    random += random_range(9187);

    checksum = sin(checksum);
    checksum *= (checksum + 1.0001) * 40000;
    unsigned int checksum_int = (int)(checksum);

    unsigned int level_id = (checksum_int & 0x0000ffff) | (random & 0xffff0000);
    return level_id;
}

// Load a level from file
topol::topol(const char* filename) {
    if (InternalsLgrFilenames[1] == nullptr) {
        load_internal_lgr_filenames();
    }
    if (strlen(filename) > 20) {
        internal_error("topol::topol strlen(filename) > 20");
    }

    char real_filename[24];
    strcpy(real_filename, filename);
    int internal_index = get_internal_index(real_filename);
    if (internal_index > 0) {
        // Load internal level
        strcpy(real_filename, InternalFilenames[internal_index]);
        load_internal(real_filename); // OBJDIFF: minor - asm in different order here and there
        char lgrpath[40];
        sprintf(lgrpath, "lgr\\%s.lgr", InternalsLgrFilenames[internal_index]);
        if (access(lgrpath, 0) == 0) {
            strcpy(lgrname, InternalsLgrFilenames[internal_index]);
        }
    } else {
        // Load external level
        load_external(real_filename);
    }
}

// Load external level
void topol::load_external(const char* filename) {
    // OBJDIFF: minor - stack order
    objects_flipped = false;
    topology_errors = false;
    locked = false;
    topten_file_offset = 0;
    memset(&toptens, 0, sizeof(toptens));
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        polygons[i] = nullptr;
    }
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        objects[i] = nullptr;
    }
    for (int i = 0; i < TOPOL_MAX_SPRITES; i++) {
        sprites[i] = nullptr;
    }

    char path[40];
    sprintf(path, "lev\\%s", filename);
    FILE* h = fopen(path, "rb");
    if (!h) {
        internal_error("topol failed to open file!: ", path);
    }

    char tmp[10] = "AAAAA";
    if (fread(tmp, 1, 5, h) != 5) {
        internal_error("topol failed to read from file!");
    }
    if (strncmp(tmp, "POT", 3) != 0) {
        internal_error("topol level file header is invalid!");
    }

    level_id = 0;
    double integrity_checksum = 0;
    int version = tmp[4] - '0' + 10 * (tmp[3] - '0');

    if (version > 14) {
        external_error("Level file's version is too new!: ", filename);
    }
    if (version != 6 && version != 14) {
        external_error("Corrupt level file!: ", filename);
    }

    if (version >= 13) {
        int hashed_checksum;
        if (fread(&hashed_checksum, 1, 2, h) != 2) {
            internal_error("topol failed to read from file!");
        }
    }

    if (fread(&level_id, 1, 4, h) != 4) {
        internal_error("topol failed to read from file!");
    }
    if (fread(&integrity_checksum, 1, sizeof(integrity_checksum), h) != sizeof(double)) {
        internal_error("topol failed to read from file!");
    }

    double integrity_shareware;
    if (fread(&integrity_shareware, 1, sizeof(integrity_shareware), h) != sizeof(integrity_shareware)) {
        internal_error("topol failed to read from file!");
    }
    if (integrity_shareware + integrity_checksum < 9786.0 || integrity_shareware + integrity_checksum > 36546.0) {
        internal_error("topol failed shareware integrity check!");
    }

    double integrity_topology_errors;
    if (fread(&integrity_topology_errors, 1, sizeof(integrity_topology_errors), h) !=
        sizeof(integrity_topology_errors)) {
        internal_error("topol failed to read from file!");
    }
    if (integrity_topology_errors + integrity_checksum < 9786.0 ||
        integrity_topology_errors + integrity_checksum > 36546.0) {
        internal_error("topol failed topology error integrity check!");
    }
    if (integrity_topology_errors + integrity_checksum > 20000.0) {
        topology_errors = true;
    }

    double integrity_locked;
    if (fread(&integrity_locked, 1, sizeof(integrity_locked), h) != sizeof(integrity_locked)) {
        internal_error("topol failed to read from file!");
    }
    if (integrity_locked + integrity_checksum < 9875.0 || integrity_locked + integrity_checksum > 32345.0) {
        internal_error("topol failed locked integrity check!");
    }
    if (integrity_locked + integrity_checksum > 20000.0) {
        locked = true;
    }

    int levelname_length = LEVELNAME_LENGTH;
    if (version < 14) {
        levelname_length = LEVELNAME_LENGTH_LEGACY;
    }
    fread(levelname, 1, levelname_length + 1, h);
    levelname[levelname_length] = 0;

    if (version > 6) {
        fread(lgrname, 1, 16, h);
        lgrname[15] = 0;
    } else {
        strcpy(lgrname, "default");
    }

    if (version >= 8) {
        fread(foreground_name, 1, 10, h);
        foreground_name[9] = 0;
        fread(background_name, 1, 10, h);
        background_name[9] = 0;
    } else {
        strcpy(foreground_name, "ground");
        strcpy(background_name, "sky");
    }

    if (version < 14) {
        fseek(h, 100, SEEK_SET);
    }

    double encrypted_polygon_count = 0;
    if (fread(&encrypted_polygon_count, 1, sizeof(encrypted_polygon_count), h) != sizeof(encrypted_polygon_count)) {
        internal_error("topol failed to read from file!");
    }

    int polygon_count = (int)encrypted_polygon_count;
    if (polygon_count > TOPOL_MAX_POLYGONS) {
        internal_error("topol::topol polygon_count > TOPOL_MAX_POLYGONS!: ");
    }
    if (polygon_count <= 0) {
        internal_error("topol::topol polygon_count <= 0!");
    }

    for (int i = 0; i < polygon_count; i++) {
        polygons[i] = new polygon(h, version);
    }

    double encrypted_object_count = 0;
    if (fread(&encrypted_object_count, 1, sizeof(encrypted_object_count), h) != sizeof(encrypted_object_count)) {
        internal_error("topol failed to read from file!");
    }

    int object_count = (int)encrypted_object_count;
    if (object_count > TOPOL_MAX_OBJECTS) {
        internal_error("topol::topol object_count > TOPOL_MAX_OBJECTS!: ");
    }
    if (object_count <= 0) {
        internal_error("topol::topol object_count <= 0!");
    }

    for (int i = 0; i < object_count; i++) {
        objects[i] = new object(h, version);
    }

    if (version > 6) {
        double encrypted_sprite_count = 0;
        if (fread(&encrypted_sprite_count, 1, sizeof(encrypted_sprite_count), h) != sizeof(encrypted_sprite_count)) {
            internal_error("topol failed to read from file!");
        }

        int sprite_count = (int)encrypted_sprite_count;
        if (sprite_count > TOPOL_MAX_SPRITES) {
            internal_error("topol::topol sprite_count > TOPOL_MAX_SPRITES!: ");
        }
        if (sprite_count < 0) {
            internal_error("topol::topol sprite_count < 0!");
        }

        if (version < 8) {
            if (sprite_count > 0) {
                internal_error("version < 8 && sprite_count > 0!", filename);
            }
        }
        for (int i = 0; i < sprite_count; i++) {
            sprites[i] = new sprite(h);
        }
    }

    // Top ten (optional)
    // Store the position of the topten so we can write to it later
    topten_file_offset = ftell(h);
    if (topten_file_offset < 6) {
        internal_error("topol topten_file_offset < 6");
    }
    int magic_number_start = 0;
    if (fread(&magic_number_start, 1, sizeof(magic_number_start), h) == sizeof(magic_number_start)) {
        if (magic_number_start == TOPOL_TOP_TEN_MAGIC_NUMBER_START) {
            if (!read_encrypted(&toptens, sizeof(toptens), h)) {
                memset(&toptens, 0, sizeof(toptens));
            } else {
                int magic_number_end;
                if (fread(&magic_number_end, 1, sizeof(magic_number_end), h) != sizeof(magic_number_end) ||
                    magic_number_end != TOPOL_TOP_TEN_MAGIC_NUMBER_END) {
                    memset(&toptens, 0, sizeof(toptens));
                }
            }
        }
    }

    fclose(h);

    // Verify checksum
    double calculated_checksum = checksum(version > 6);
    if (fabs(calculated_checksum - integrity_checksum) > 0.01) {
        external_error("Corrupt .LEV file!: ", filename);
    }
}

// Load an internal level
void topol::load_internal(const char* filename) {
    // OBJDIFF: minor - stack is in wrong order, function is otherwise ok
    objects_flipped = false;
    topology_errors = false;
    locked = false;
    topten_file_offset = 0;
    memset(&toptens, 0, sizeof(toptens));
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        polygons[i] = nullptr;
    }
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        objects[i] = nullptr;
    }
    for (int i = 0; i < TOPOL_MAX_SPRITES; i++) {
        sprites[i] = nullptr;
    }

    const char* path = filename;
    FILE* h = qopen(path, "rb"); // Difference: qopen instead of fopen
    if (!h) {
        internal_error("topol failed to open file!: ", path);
    }

    char tmp[10] = "AAAAA";
    if (fread(tmp, 1, 5, h) != 5) {
        internal_error("topol failed to read from file!");
    }
    if (strncmp(tmp, "@@^!@", 3) != 0) { // Difference: magic string instead of POT14
        internal_error("topol level file header is invalid");
    }

    level_id = 0;
    double integrity_checksum = 0;
    int version = 14;

    int hashed_checksum;
    if (fread(&hashed_checksum, 1, 2, h) != 2) {
        internal_error("topol failed to read from file!");
    }

    if (fread(&level_id, 1, 4, h) != 4) {
        internal_error("topol failed to read from file!");
    }
    if (fread(&integrity_checksum, 1, sizeof(integrity_checksum), h) != sizeof(double)) {
        internal_error("topol failed to read from file!");
    }

    double integrity_shareware;
    if (fread(&integrity_shareware, 1, sizeof(integrity_shareware), h) != sizeof(integrity_shareware)) {
        internal_error("topol failed to read from file!");
    }
    if (integrity_shareware + integrity_checksum < 9786.0 || integrity_shareware + integrity_checksum > 36546.0) {
        internal_error("topol failed shareware integrity check!");
    }

    double integrity_topology_errors;
    if (fread(&integrity_topology_errors, 1, sizeof(integrity_topology_errors), h) !=
        sizeof(integrity_topology_errors)) {
        internal_error("topol failed to read from file!");
    }
    if (integrity_topology_errors + integrity_checksum < 9786.0 ||
        integrity_topology_errors + integrity_checksum > 36546.0) {
        internal_error("topol failed topology error integrity check!");
    }
    if (integrity_topology_errors + integrity_checksum > 20000.0) {
        topology_errors = true;
    }

    double integrity_locked;
    if (fread(&integrity_locked, 1, sizeof(integrity_locked), h) != sizeof(integrity_locked)) {
        internal_error("topol failed to read from file!");
    }
    if (integrity_locked + integrity_checksum < 9875.0 || integrity_locked + integrity_checksum > 32345.0) {
        internal_error("topol failed locked integrity check!");
    }
    if (integrity_locked + integrity_checksum > 20000.0) {
        locked = true;
    }

    int levelname_length = LEVELNAME_LENGTH;
    fread(levelname, 1, levelname_length + 1, h);
    levelname[levelname_length] = 0;

    fread(lgrname, 1, 16, h);
    lgrname[15] = 0;

    fread(foreground_name, 1, 10, h);
    foreground_name[9] = 0;
    fread(background_name, 1, 10, h);
    background_name[9] = 0;

    double encrypted_polygon_count = 0;
    if (fread(&encrypted_polygon_count, 1, sizeof(encrypted_polygon_count), h) != sizeof(encrypted_polygon_count)) {
        internal_error("topol failed to read from file!");
    }

    int polygon_count = (int)encrypted_polygon_count;
    if (polygon_count > TOPOL_MAX_POLYGONS) {
        internal_error("topol::topol polygon_count > TOPOL_MAX_POLYGONS!: ");
    }
    if (polygon_count <= 0) {
        internal_error("topol::topol polygon_count <= 0!");
    }

    // Difference: object count is displaced to here in file
    double encrypted_object_count = 0;
    if (fread(&encrypted_object_count, 1, sizeof(encrypted_object_count), h) != sizeof(encrypted_object_count)) {
        internal_error("topol failed to read from file!");
    }

    int object_count = (int)encrypted_object_count;
    if (object_count > TOPOL_MAX_OBJECTS) {
        internal_error("topol::topol object_count > TOPOL_MAX_OBJECTS!: ");
    }
    if (object_count <= 0) {
        internal_error("topol::topol object_count <= 0!");
    }

    for (int i = 0; i < polygon_count; i++) {
        polygons[i] = new polygon(h, version);
    }

    for (int i = 0; i < object_count; i++) {
        objects[i] = new object(h, version);
    }

    double encrypted_sprite_count = 0;
    if (fread(&encrypted_sprite_count, 1, sizeof(encrypted_sprite_count), h) != sizeof(encrypted_sprite_count)) {
        internal_error("topol failed to read from file!");
    }

    int sprite_count = (int)encrypted_sprite_count;
    if (sprite_count > TOPOL_MAX_SPRITES) {
        internal_error("topol::topol sprite_count > TOPOL_MAX_SPRITES!: ");
    }
    if (sprite_count < 0) {
        internal_error("topol::topol sprite_count < 0!");
    }

    for (int i = 0; i < sprite_count; i++) {
        sprites[i] = new sprite(h);
    }

    // Difference: Skip topten data part; topten_file_offset remains 0

    qclose(h); // Difference: qclose

    // Checksum
    double calculated_checksum = checksum(true);
    if (fabs(calculated_checksum - integrity_checksum) > 0.01) {
        external_error("Corrupt .LEV file!: ", filename);
    }
}

// Save a level
void topol::save(const char* filename, bool skip_topology_check) {
    // Reset topten
    memset(&toptens, 0, sizeof(toptens));

    LevelSaved = true;

    if (objects_flipped) {
        internal_error("topol::save objects_flipped!");
    }
    if (skip_topology_check) {
        topology_errors = false;
    } else {
        topology_errors = check_topology(false);
        if (topology_errors && locked) {
            dialog("You cannot save this file as a locked file because there are",
                   "some topology errors in the design and you could not play on it!");
            return;
        }
    }
    char tmp[40];
    sprintf(tmp, "lev\\%s", filename);
    FILE* h = fopen(tmp, "wb");
    if (!h) {
        internal_error("topol::save failed to open file!: ", tmp);
    }

    fwrite("POT14", 1, 5, h);

    // Generate checksum and level id
    double integrity_checksum = checksum(true);
    level_id = generate_level_id(integrity_checksum);
    fwrite(&level_id, 1, 2, h); // hashed_checksum
    fwrite(&level_id, 1, sizeof(level_id), h);
    fwrite(&integrity_checksum, 1, sizeof(integrity_checksum), h);

    double integrity_shareware = 11877.0 + random_range(5871) - integrity_checksum;
    fwrite(&integrity_shareware, 1, sizeof(integrity_shareware), h);

    double integrity_topology_errors = 11877.0 + random_range(5871) - integrity_checksum;
    if (topology_errors) {
        integrity_topology_errors = 20961.0 + random_range(4982) - integrity_checksum;
    }
    fwrite(&integrity_topology_errors, 1, sizeof(integrity_topology_errors), h);

    double integrity_locked = 12112.0 + random_range(6102) - integrity_checksum;
    if (locked) {
        integrity_locked = 23090.0 + random_range(6310) - integrity_checksum;
    }
    fwrite(&integrity_locked, 1, sizeof(integrity_topology_errors), h);

    fwrite(levelname, 1, LEVELNAME_LENGTH + 1, h);
    fwrite(lgrname, 1, 16, h);
    fwrite(foreground_name, 1, 10, h);
    fwrite(background_name, 1, 10, h);

    int polygon_count = 0;
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        if (polygons[i]) {
            polygon_count++;
        }
    }
    double encrypted_polygon_count = polygon_count + 0.4643643;

    int object_count = 0;
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        if (objects[i]) {
            object_count++;
        }
    }
    double encrypted_object_count = object_count + 0.4643643;

    fwrite(&encrypted_polygon_count, 1, sizeof(encrypted_polygon_count), h);
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        if (polygons[i]) {
            polygons[i]->save(h, this);
        }
    }

    fwrite(&encrypted_object_count, 1, sizeof(encrypted_object_count), h);
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        if (objects[i]) {
            objects[i]->save(h);
        }
    }

    int sprite_count = 0;
    for (int i = 0; i < TOPOL_MAX_SPRITES; i++) {
        if (sprites[i]) {
            sprite_count++;
        }
    }
    double encrypted_sprite_count = sprite_count + 0.2345672;
    fwrite(&encrypted_sprite_count, 1, sizeof(encrypted_sprite_count), h);
    for (int i = 0; i < TOPOL_MAX_SPRITES; i++) {
        if (sprites[i]) {
            sprites[i]->save(h);
        }
    }

    int magic_number = TOPOL_TOP_TEN_MAGIC_NUMBER_START;
    fwrite(&magic_number, 1, sizeof(int), h);
    write_encrypted(&toptens, sizeof(toptens), h);
    magic_number = TOPOL_TOP_TEN_MAGIC_NUMBER_END;
    fwrite(&magic_number, 1, sizeof(int), h);

    fclose(h);

    if (topology_errors) {
        dialog("Though the level file was successfully saved, there are some errors in the design.",
               "You cannot play on this level until you correct these problems. To see what the",
               "problems are, please push the Check Topology button in the editor.");
    }
}

// Save top ten to external level
void topol::save_topten(const char* filename) {
    if (topten_file_offset < 6) {
        // Internal level
        internal_error("topol::save_topten cannot be used on internal level");
    }
    char path[40];
    sprintf(path, "lev\\%s", filename);
    FILE* h = fopen(path, "r+b");
    if (!h) {
        external_error("Could not open file!", path);
    }
    if (fseek(h, topten_file_offset, SEEK_SET) != 0) {
        external_error("Could not write to file:", path);
    }
    int magic_number = TOPOL_TOP_TEN_MAGIC_NUMBER_START;
    if (fwrite(&magic_number, 1, sizeof(magic_number), h) != sizeof(magic_number)) {
        external_error("Could not write file:", path);
    }
    if (write_encrypted(&toptens, sizeof(toptens), h) == 0) {
        external_error("Could not write file:", path);
    }
    magic_number = TOPOL_TOP_TEN_MAGIC_NUMBER_END;
    if (fwrite(&magic_number, 1, sizeof(magic_number), h) != sizeof(magic_number)) {
        external_error("Could not write file:", path);
    }
    fclose(h);
}

// Get the min/max dimensions of level, optionally including objects/sprites
void topol::get_min_max(double* px1, double* py1, double* px2, double* py2, bool check_objects_and_sprites) {
    *px1 = 100000000000.0;
    *py1 = 100000000000.0;
    *px2 = -100000000000.0;
    *py2 = -100000000000.0;
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        if (polygons[i]) {
            polygons[i]->update_min_max(px1, py1, px2, py2);
        }
    }
    if (check_objects_and_sprites) {
        for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
            if (objects[i]) {
                if (*px1 > objects[i]->r.x) {
                    *px1 = objects[i]->r.x;
                }
                if (*px2 < objects[i]->r.x) {
                    *px2 = objects[i]->r.x;
                }
                if (*py1 > objects[i]->r.y) {
                    *py1 = objects[i]->r.y;
                }
                if (*py2 < objects[i]->r.y) {
                    *py2 = objects[i]->r.y;
                }
            }
        }
        for (int i = 0; i < TOPOL_MAX_SPRITES; i++) {
            if (sprites[i]) {
                if (*px1 > sprites[i]->r.x) {
                    *px1 = sprites[i]->r.x;
                }
                if (*px2 < sprites[i]->r.x) {
                    *px2 = sprites[i]->r.x;
                }
                if (*py1 > sprites[i]->r.y) {
                    *py1 = sprites[i]->r.y;
                }
                if (*py2 < sprites[i]->r.y) {
                    *py2 = sprites[i]->r.y;
                }
            }
        }
    }
}

// Get level checksum
double topol::checksum(bool check_sprites) {
    double sum = 0.0;
    for (int i = 0; i < TOPOL_MAX_POLYGONS; i++) {
        if (polygons[i]) {
            sum += polygons[i]->checksum();
        }
    }
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        if (objects[i]) {
            sum += objects[i]->checksum();
        }
    }
    if (check_sprites) {
        for (int i = 0; i < TOPOL_MAX_SPRITES; i++) {
            if (sprites[i]) {
                sum += sprites[i]->checksum();
            }
        }
    }
    return CHECKSUM_MULTIPLIER * sum;
}

vect2 StartingPositionOffset;

// Initialize objects and set them active
int topol::activate_objects(motorst* pmot) {
    int apple_count = 0;
    bool start_found = false;
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        // TODO like in many places, we don't use "this" but use the singleton instead
        object* pobj = Ptop->objects[i];
        if (!pobj) {
            continue;
        }
        // Set a random phase to every object
        int rand = random_range(1000);
        pobj->floating_phase_int = rand;
        pobj->floating_phase = rand * Pi * 0.002;
        pobj->active = 1;
        if (pobj->type == TYPE_FOOD) {
            // Count apples
            apple_count++;
        }
        if (pobj->type == TYPE_START) {
            // Only allow one start object
            if (start_found) {
                internal_error("topol::activate_objects start already found!");
            }
            start_found = true;
            // Hide start object. Store the bike position to respawn in flag tag mode
            pobj->active = 0;
            StartingPositionOffset = pobj->r - pmot->left_wheel.r;
            pmot->bike.r = pmot->bike.r + StartingPositionOffset;
            pmot->left_wheel.r = pmot->left_wheel.r + StartingPositionOffset;
            pmot->right_wheel.r = pmot->right_wheel.r + StartingPositionOffset;
            pmot->body_r = pmot->body_r + StartingPositionOffset;
        }
    }
    if (!start_found) {
        internal_error("topol::activate_objects start not found!");
    }
    return apple_count;
}

// Verify that there are no object gaps, then sort objects as
// Killer, Apple, Exit, Start
void topol::sort_objects() {
    // Count objects
    int count = 0;
    for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
        if (Ptop->objects[i]) {
            count += 1;
        }
    }
    // Crash if any empty gaps in the list
    for (int i = 0; i < count; i++) {
        if (Ptop->objects[i] == nullptr) {
            internal_error("topol::sort_objects has a gap!");
        }
    }
    // We need a Start and Exit at least
    if (count < 2) {
        internal_error("topol::sort_objects count < 2!");
    }
    // Bubble sort in following priority: Killer, Apple, Exit, Start
    for (int j = 0; j < count + 4; j++) {
        for (int i = 0; i < count - 1; i++) {
            object* pobj1 = Ptop->objects[i];
            object* pobj2 = Ptop->objects[i + 1];
            int type1 = pobj1->type;
            int type2 = pobj2->type;

            int score1 = 10;
            if (type1 == TYPE_KILLER) {
                score1 = 1;
            }
            if (type1 == TYPE_FOOD) {
                score1 = 2;
            }
            if (type1 == TYPE_EXIT) {
                score1 = 3;
            }

            int score2 = 10;
            if (type2 == TYPE_KILLER) {
                score2 = 1;
            }
            if (type2 == TYPE_FOOD) {
                score2 = 2;
            }
            if (type2 == TYPE_EXIT) {
                score2 = 3;
            }

            if (score1 > score2) {
                object tmp = *pobj1;
                *pobj1 = *pobj2;
                *Ptop->objects[i + 1] = tmp;
            }
        }
    }
}

// Get the pointer reference from index
object* topol::get_object(int index) {
    if (index < 0 || index >= TOPOL_MAX_OBJECTS) {
        internal_error("topol::get_object index < 0 || index >= TOPOL_MAX_OBJECTS!");
    }
    object* pobj = Ptop->objects[index];
    if (!pobj) {
        internal_error("topol::get_object !pobj!");
    }
    return pobj;
}

// Invert the y of all objects (needs to be inverted for in-game, and uninverted in editor)
void topol::flip_objects() {
    if (!objects_flipped) {
        objects_flipped = true;
        for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
            object* pobj = Ptop->objects[i];
            if (pobj) {
                pobj->r.y = -pobj->r.y;
            }
        }
    }
}

// Uninvert the y of all objects
void topol::unflip_objects() {
    if (objects_flipped) {
        objects_flipped = false;
        for (int i = 0; i < TOPOL_MAX_OBJECTS; i++) {
            object* pobj = Ptop->objects[i];
            if (pobj) {
                pobj->r.y = -pobj->r.y;
            }
        }
    }
}