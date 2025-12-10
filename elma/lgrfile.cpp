#include "lgrfile.h"
#include "anim.h"
#include "d_pic.h"
#include "dialog.h"
#include "ecset.h"
#include "edituj.h"
#include "kiraj320.h"
#include "kiskep.h"
#include "koveto.h"
#include "menukep.h"
#include "pic8.h"
#include "topol.h"
#include "w_dd.h"
#include "w_v.h"
#include "all.h"

#define LGR_FILE_MAGIC_NUMBER 187565543
#define LGR_PICTURE_MAX_MEMORY 600000
#define LGR_MASK_MAX_MEMORY 60000
#define LGR_TEXTURE_MINIMUM_WIDTH 600

lgrfile* Plgr;
static char CurrentLgrName[30];                    // Current Lgr name
static unsigned char* PictureBuffer;               // Picture data buffer
static mask_datum MaskBuffer[LGR_MASK_MAX_MEMORY]; // Mask data buffer

// Load an lgr file (only if the name changed)
void load_lgr_file(const char* lgrname) {
    if (strlen(lgrname) > 8) {
        internal_error("load_lgr_file strlen( lgrname ) > 8!");
    }
    // We already loaded lgr, exit
    if (strcmpi(lgrname, CurrentLgrName) == 0) {
        return;
    }
    char path[30];
    sprintf(path, "lgr\\%s.lgr", lgrname);
    if (access(path, 0) != 0) {
        // LGR not found
        if (!Ptop) {
            internal_error("load_lgr_file !Ptop!");
        }

        // Display warning
        char tmp[20];
        strcpy(tmp, lgrname);
        strcat(tmp, ".LGR");
        blit8(BufferBall, BufferMain);
        BufferMain->fill_box(BackgroundPaletteId);
        blit_front(BufferMain);
        if (!InEditor) {
            Peditorpal->set();
        }
        dialog("LGR file not found!", "The level file uses the pictures that are stored in this LGR file:", tmp,
               "This file doesn\'t exist in the LGR directory, so the DEFAULT.LGR file will be loaded.",
               "This level file will look now different from that it was designed to look.");
        if (!InEditor) {
            Pmenupal->set();
        }
        blit8(BufferMain, BufferBall);
        blit_front(BufferMain);

        // Set current level's lgr to DEFAULT and then try to load it
        strcpy(Ptop->lgrname, "DEFAULT");
        LevelChanged = true;
        if (strcmpi(CurrentLgrName, "DEFAULT") == 0) {
            return;
        }
        strcpy(path, "lgr\\default.lgr");
        strcpy(CurrentLgrName, "DEFAULT"); // TODO this is overwritten below, could clean up
        if (access(path, 0) != 0) {
            external_error("Could not open file LGR\\DEFAULT.LGR!");
        }
    }
    // Load the lgr
    strcpy(CurrentLgrName, lgrname); // TODO shouldn't this overwrite DEFAULT above? I'm confused
    if (Plgr) {
        delete Plgr;
    }
    Plgr = new lgrfile(CurrentLgrName);
}

// Slice the bike into 4 pieces, each less than 255x255
bike_box BikeBox1 = {3, 36, 147, 184};
bike_box BikeBox2 = {32, 183, 147, 297};
bike_box BikeBox3 = {146, 141, 273, 264};
bike_box BikeBox4 = {272, 181, 353, 244};

// Cut out one slice of the bike into a affine_pic
static void bike_slice(pic8* pbike, affine_pic** ppaffine, bike_box* pbox) {
    pic8* ppic = new pic8(pbox->x2 - pbox->x1 + 1, pbox->y2 - pbox->y1 + 1);
    blit8(ppic, pbike, -pbox->x1, -pbox->y1);
    *ppaffine = new affine_pic(nullptr, ppic);
}

// Cut the bike pic into 4 pieces
void lgrfile::chop_bike(pic8* pbike, bike_pictures* pbp) {
    bike_slice(pbike, &pbp->pbike_part1, &BikeBox1);
    bike_slice(pbike, &pbp->pbike_part2, &BikeBox2);
    bike_slice(pbike, &pbp->pbike_part3, &BikeBox3);
    bike_slice(pbike, &pbp->pbike_part4, &BikeBox4);

    // Transparency taken from topleft corner of BikeBox1
    pbp->pbike_part4->transparency = pbp->pbike_part1->transparency;
    pbp->pbike_part3->transparency = pbp->pbike_part4->transparency;
    pbp->pbike_part2->transparency = pbp->pbike_part3->transparency;
}

// Get the transparency palette id
static int get_transparency_id(Transparency type, pic8* ppic) {
    switch (type) {
    case TRANSPARENCY_SOLID:
        return -1;
    case TRANSPARENCY_PALETTE:
        return 0;
    case TRANSPARENCY_TOPLEFT:
        return ppic->gpixel(0, 0);
    case TRANSPARENCY_TOPRIGHT:
        return ppic->gpixel(ppic->getxsize() - 1, 0);
    case TRANSPARENCY_BOTTOMLEFT:
        return ppic->gpixel(0, ppic->getysize() - 1);
    case TRANSPARENCY_BOTTOMRIGHT:
        return ppic->gpixel(ppic->getxsize() - 1, ppic->getysize() - 1);
    }
    internal_error("get_transparency_id");
    return -1;
}

// Store a picture into the lgr
// Compression format:
//  {Big-endian unsigned short: transparent length or 0xFFFF if end of row,
//   Big-endian unsigned short: non-transparent length,
//   Raw pixel data
//  }
void lgrfile::add_picture(pic8* ppic, piclist* ppiclist, int index) {
    if (picture_count >= LGR_MAX_PICTURES) {
        external_error("Too many pictures in lgr file!");
    }
    // Set picture properties
    picture* ppicture = &pictures[picture_count];
    strcpy(ppicture->name, ppiclist->names[index]);
    ppicture->default_distance = ppiclist->distances[index];
    ppicture->default_clipping = ppiclist->clippings[index];
    ppicture->width = ppic->getxsize();
    ppicture->height = ppic->getysize();

    // Compress picture data
    if (ppicture->width > LGR_PICTURE_MAX_LENGTH) {
        external_error("Picture xsize is too big!", ppicture->name);
    }
    int transparency = get_transparency_id(ppiclist->transparencies[index], ppic);
    if (transparency < 0) {
        external_error("Picture must be transparent in lgr file!", ppicture->name);
    }
    if (!PictureBuffer) {
        PictureBuffer = new unsigned char[LGR_PICTURE_MAX_MEMORY + 10];
        if (!PictureBuffer) {
            internal_error("Not enough memory!");
        }
    }
    int buffer_offset = 0;
    for (int i = 0; i < ppicture->height; i++) {
        unsigned char* prow = ppic->rows[i];
        if (buffer_offset > LGR_PICTURE_MAX_MEMORY) {
            external_error("Picture is too big in lgr file! Picture name:", ppicture->name);
        }
        int j = 0;
        while (true) {
            // Skip pixels
            int skip = count_consecutive_transparent_pixels(j, ppicture->width, prow, transparency);
            if (skip > LGR_PICTURE_MAX_LENGTH) {
                internal_error("add_picture skip > LGR_PICTURE_MAX_LENGTH");
            }
            PictureBuffer[buffer_offset] = skip / 256;
            PictureBuffer[buffer_offset + 1] = skip % 256;
            j += skip;
            if (j >= ppicture->width) {
                break;
            }
            buffer_offset += 2;
            // Solid pixels
            int count = count_consecutive_solid_pixels(j, ppicture->width, prow, transparency);
            if (count <= 0) {
                internal_error("add_picture count <= 0");
            }
            if (count > LGR_PICTURE_MAX_LENGTH) {
                internal_error("add_picture count > LGR_PICTURE_MAX_LENGTH");
            }
            PictureBuffer[buffer_offset] = count / 256;
            PictureBuffer[buffer_offset + 1] = count % 256;
            buffer_offset += 2;
            if (buffer_offset + count > LGR_PICTURE_MAX_MEMORY) {
                external_error("Picture is too big in lgr file! Picture name:", ppicture->name);
            }
            memcpy(&PictureBuffer[buffer_offset], &prow[j], count);
            j += count;
            buffer_offset += count;
        }
        // End of row
        PictureBuffer[buffer_offset] = 0xFF;
        PictureBuffer[buffer_offset + 1] = 0xFF;
        buffer_offset += 2;
    }
    ppicture->compressed_data = new unsigned char[buffer_offset + 10];
    if (!ppicture->compressed_data) {
        internal_error("Not enough memory!");
    }
    memcpy(ppicture->compressed_data, PictureBuffer, buffer_offset);
    picture_count += 1;
}

// Store a texture into the lgr
void lgrfile::add_texture(pic8* ppic, piclist* ppiclist, int index) {
    if (texture_count >= LGR_MAX_TEXTURES) {
        external_error("Too many textures in lgr file!");
    }
    flip_pic(ppic);
    texture* ptexture = &textures[texture_count];
    if (ppiclist) {
        // Copy all the properties
        strcpy(ptexture->name, ppiclist->names[index]);
        ptexture->ppic = ppic;
        ptexture->default_distance = ppiclist->distances[index];
        ptexture->default_clipping = ppiclist->clippings[index];
        ptexture->is_qgrass = false;
        texture_count += 1;
        return;
    }
    // QGRASS special case
    strcpy(ptexture->name, "qgrass");
    ptexture->ppic = ppic;
    ptexture->default_distance = 450;
    ptexture->default_clipping = CLIP_GROUND;
    ptexture->is_qgrass = true;
    texture_count += 1;
    return;
}

// Store a mask into the lgr
void lgrfile::add_mask(pic8* ppic, piclist* ppiclist, int index) {
    // OBJDIFF at start and end of function
    if (mask_count >= LGR_MAX_MASKS) {
        external_error("Too many masks in lgr file!");
    }
    // Copy properties
    mask* pmask = &masks[mask_count];
    strcpy(pmask->name, ppiclist->names[index]);
    pmask->width = ppic->getxsize();
    pmask->height = ppic->getysize();

    // Special compression format type
    int buffer_offset = 0;
    int transparency = get_transparency_id(ppiclist->transparencies[index], ppic);
    if (transparency >= 0) {
        for (int i = 0; i < pmask->height; i++) {
            // Transparent data
            unsigned char* prow = ppic->rows[i];
            int j = count_consecutive_transparent_pixels(0, pmask->width, prow, transparency);
            if (j > 0) {
                MaskBuffer[buffer_offset].type = MASK_ENCODING_TRANSPARENT;
                MaskBuffer[buffer_offset].length = j;
                buffer_offset += 1;
            }
            while (j <= pmask->width - 1) {
                // Solid data
                int count = count_consecutive_solid_pixels(j, pmask->width, prow, transparency);
                if (count <= 0) {
                    internal_error("add_mask count <= 0");
                }
                MaskBuffer[buffer_offset].type = MASK_ENCODING_SOLID;
                MaskBuffer[buffer_offset].length = count;
                buffer_offset += 1;
                if (buffer_offset > LGR_MASK_MAX_MEMORY - 10) {
                    external_error("Mask picture is too complicated!:", ppiclist->names[index]);
                }
                j += count;

                // Transparent data
                int skip = count_consecutive_transparent_pixels(j, pmask->width, prow, transparency);
                if (skip > 0) {
                    MaskBuffer[buffer_offset].type = MASK_ENCODING_TRANSPARENT;
                    MaskBuffer[buffer_offset].length = skip;
                    buffer_offset += 1;
                }
                j += skip;
            }
            // End of row
            MaskBuffer[buffer_offset].type = MASK_ENCODING_END_OF_LINE;
            MaskBuffer[buffer_offset].length = 0;
            buffer_offset += 1;
        }
    } else {
        // Solid square special case
        for (int i = 0; i < pmask->height; i++) {
            MaskBuffer[buffer_offset].type = MASK_ENCODING_SOLID;
            MaskBuffer[buffer_offset].length = pmask->width;
            buffer_offset += 1;
            MaskBuffer[buffer_offset].type = MASK_ENCODING_END_OF_LINE;
            MaskBuffer[buffer_offset].length = 0;
            buffer_offset += 1;
        }
    }
    pmask->compressed_data = new mask_datum[buffer_offset];
    if (!pmask->compressed_data) {
        internal_error("Memory!");
    }
    for (int i = 0; i < buffer_offset; i++) {
        pmask->compressed_data[i].length = MaskBuffer[i].length;
        pmask->compressed_data[i].type = MaskBuffer[i].type;
    }
    delete ppic;
    mask_count += 1;
    return;
}

/* Gets the palette data from the q1bike. h must be pointing to the end of the pcx file, not the start!
 * Palette values are divided by 4, as usual */
static unsigned char* create_lgr_palette(FILE* h) {
    unsigned char* ppal = new unsigned char[256 * 3];
    if (fseek(h, -256 * 3 - 1, SEEK_CUR) != 0) {
        internal_error("create_lgr_palette cannot back up 769 bytes");
    }
    unsigned char palette_header;
    if (fread(&palette_header, 1, 1, h) != 1) {
        internal_error("create_lgr_palette: failed to read file!");
    }
    if (palette_header != 0x0C) {
        // No pcx palette found
        internal_error("create_lgr_palette: palette data header invalid");
    }
    if (fread(ppal, 1, 256 * 3, h) != 256 * 3) {
        internal_error("create_lgr_palette: failed to read file!");
    }
    for (int i = 0; i < 256 * 3; i++) {
        ppal[i] /= 4;
    }

    return ppal;
}

// Map the 256 lgr palette colors to either the brightest or darkest color
// Used to draw the timer
static unsigned char* create_timer_palettemap(unsigned char* pal) {
    unsigned char* pmap = new unsigned char[256 + 4];
    if (!pmap) {
        internal_error("create_timer_palettemap memory");
    }

    // Find brightest color of the palette
    int brightest_color_value = -1;
    int brightest_color_index = 0;
    int i;
    for (i = 0; i < 256; i++) {
        int color_value = pal[i * 3 + 0] + pal[i * 3 + 1] + pal[i * 3 + 2];
        if (brightest_color_value < color_value) {
            brightest_color_value = color_value;
            brightest_color_index = i;
        }
    }

    // Find darkest color of the palette
    int darkest_color_value = 1000;
    int darkest_color_index = 0;
    for (i = 0; i < 256; i++) {
        int color_value = pal[i * 3 + 0] + pal[i * 3 + 1] + pal[i * 3 + 2];
        if (darkest_color_value > color_value) {
            darkest_color_value = color_value;
            darkest_color_index = i;
        }
    }

    // Map each color from the palette to the darkest or brightest color
    for (i = 0; i < 256; i++) {
        if (pal[i * 3 + 0] < 20 && pal[i * 3 + 1] < 20 && pal[i * 3 + 2] < 20) {
            // Brightest color only if R < 80, G < 80, B < 80
            // Remember all palette numbers have been divided by 4
            pmap[i] = brightest_color_index;
        } else {
            pmap[i] = darkest_color_index;
        }
    }
    return pmap;
}

#define ERROR_CORRUPT external_error("Corrupt LGR file!:", filename)

#define LOAD_AFFINE_PIC(name, destination)                                                                             \
    if (strcmpi(cur_filename, name) == 0) {                                                                            \
        destination = new affine_pic(nullptr, ppic);                                                                   \
        continue;                                                                                                      \
    }

#define ASSERT_FILE(var, name)                                                                                         \
    if (var == nullptr) {                                                                                              \
        external_error("Picture not found in LGR file!: ", name, filename);                                            \
    }

// Load lgr file
lgrfile::lgrfile(const char* lgrname) {
    // Init
    picture_count = 0;
    mask_count = 0;
    texture_count = 0;
    memset(pictures, 0, sizeof(pictures));
    memset(masks, 0, sizeof(masks));
    memset(textures, 0, sizeof(textures));
    pgrass = nullptr;
    dd_palette = nullptr;
    palette = nullptr;
    timer_palette_map = nullptr;
    memset(&bike1, 0, sizeof(bike1));
    memset(&bike2, 0, sizeof(bike2));
    pflag = nullptr;
    pexit = nullptr;
    pkiller = nullptr;
    pframe = nullptr;
    pforeground = nullptr;
    pbackground = nullptr;
    background_name[0] = 0;
    foreground_name[0] = 0;
    food_anim_count = 0;
    memset(foods, 0, sizeof(foods));

    pgrass = new grass();
    char filename[30];
    sprintf(filename, "lgr\\%s.lgr", lgrname);
    FILE* h = fopen(filename, "rb");
    if (!h) {
        external_error("Cannot find file:", filename);
    }

    // LGR12
    char version[10];
    if (fread(version, 1, 5, h) != 5) {
        ERROR_CORRUPT;
    }
    version[5] = 0;
    if (strncmp(version, "LGR", 3) != 0) {
        external_error("This is not an LGR file!:", filename);
    }
    if (strcmp(&version[3], "12") != 0) {
        external_error("LGR file's version is too new!:", filename);
    }

    // Pcx object file count
    int pcx_length;
    if (fread(&pcx_length, 1, sizeof(pcx_length), h) != sizeof(pcx_length)) {
        ERROR_CORRUPT;
    }
    if (pcx_length < 10 || pcx_length > 3500) {
        ERROR_CORRUPT;
    }

    // Pictures.lst
    piclist* ppiclist = new piclist(h);
    if (!ppiclist) {
        internal_error("Nincs eleg memoria!");
    }

    // Iterate through the pcx objects
    pic8 *pq1bike, *pq2bike, *pqcolors;
    pq2bike = pq1bike = nullptr;
    pqcolors = nullptr;
    for (int i = 0; i < pcx_length; i++) {
        char cur_filename[30];
        if (fread(&cur_filename, 1, 20, h) != 20) {
            ERROR_CORRUPT;
        }
        int filesize = 0;
        if (fread(&filesize, 1, sizeof(filesize), h) != sizeof(filesize)) {
            ERROR_CORRUPT;
        }
        if (filesize < 1 || filesize > 10000000) {
            ERROR_CORRUPT;
        }
        int curpos = ftell(h);
        pic8* ppic = new pic8(cur_filename, h);
        fseek(h, curpos + filesize, SEEK_SET);

        if (strcmpi(cur_filename, "q1bike.pcx") == 0) {
            pq1bike = ppic;
            palette = create_lgr_palette(h);
            timer_palette_map = create_timer_palettemap(palette);
            dd_palette = new ddpal(palette);
            // Keep ppic
            continue;
        }
        if (strcmpi(cur_filename, "q2bike.pcx") == 0) {
            pq2bike = ppic;
            // Keep ppic
            continue;
        }
        LOAD_AFFINE_PIC("q1body.pcx", bike1.pbody);
        LOAD_AFFINE_PIC("q1thigh.pcx", bike1.pthigh);
        LOAD_AFFINE_PIC("q1leg.pcx", bike1.pleg);
        LOAD_AFFINE_PIC("q1wheel.pcx", bike1.pwheel);
        LOAD_AFFINE_PIC("q1susp1.pcx", bike1.psusp1);
        LOAD_AFFINE_PIC("q1susp2.pcx", bike1.psusp2);
        LOAD_AFFINE_PIC("q1forarm.pcx", bike1.pforarm);
        LOAD_AFFINE_PIC("q1up_arm.pcx", bike1.pup_arm);
        LOAD_AFFINE_PIC("q1head.pcx", bike1.phead);

        LOAD_AFFINE_PIC("q2body.pcx", bike2.pbody);
        LOAD_AFFINE_PIC("q2thigh.pcx", bike2.pthigh);
        LOAD_AFFINE_PIC("q2leg.pcx", bike2.pleg);
        LOAD_AFFINE_PIC("q2wheel.pcx", bike2.pwheel);
        LOAD_AFFINE_PIC("q2susp1.pcx", bike2.psusp1);
        LOAD_AFFINE_PIC("q2susp2.pcx", bike2.psusp2);
        LOAD_AFFINE_PIC("q2forarm.pcx", bike2.pforarm);
        LOAD_AFFINE_PIC("q2up_arm.pcx", bike2.pup_arm);
        LOAD_AFFINE_PIC("q2head.pcx", bike2.phead);

        LOAD_AFFINE_PIC("qflag.pcx", pflag);

        if (strcmpi(cur_filename, "qkiller.pcx") == 0) {
            pkiller = new anim(ppic, "qkiller.pcx");
            delete ppic;
            continue;
        }
        if (strcmpi(cur_filename, "qexit.pcx") == 0) {
            pexit = new anim(ppic, "qexit.pcx");
            delete ppic;
            continue;
        }
        if (strcmpi(cur_filename, "qframe.pcx") == 0) {
            pframe = ppic;
            // Keep ppic
            continue;
        }
        if (strcmpi(cur_filename, "qcolors.pcx") == 0) {
            pqcolors = ppic;
            // Keep ppic
            continue;
        }

        int is_food = 0;
        for (int food_i = 0; food_i < LGR_QFOOD_MAX; food_i++) {
            char qfoodname[20];
            sprintf(qfoodname, "qfood%d.pcx", food_i + 1);
            if (strcmpi(cur_filename, qfoodname) == 0) {
                foods[food_i] = new anim(ppic, qfoodname);
                delete ppic;
                ppic = nullptr;
                is_food = 1;
            }
        }
        if (is_food) {
            continue;
        }

        // QUP/QDOWN
        if (strnicmp(cur_filename, "qup_", 4) == 0) {
            pgrass->add_grass(ppic, true);
            // Keep ppic
            continue;
        }
        if (strnicmp(cur_filename, "qdown_", 6) == 0) {
            pgrass->add_grass(ppic, false);
            // Keep ppic
            continue;
        }

        // Truncate file extension
        if (strchr(cur_filename, '.') == nullptr) {
            external_error("Cannot find dot in name:", cur_filename);
        }
        strchr(cur_filename, '.')[0] = 0;

        if (strlen(cur_filename) > 8) {
            external_error("Filename is long in LGR file!:", cur_filename, filename);
        }

        // QGRASS
        if (strcmpi(cur_filename, "qgrass") == 0) {
            add_texture(ppic, nullptr, 0);
            // Keep ppic
            continue;
        }

        // Generic asset
        int list_i = ppiclist->get_index(cur_filename);
        if (list_i < 0) {
            external_error("There is no line in PICTURES.LST corresponding to picture:", cur_filename);
        }
        if (ppiclist->types[list_i] == IMAGE_PICTURE) {
            add_picture(ppic, ppiclist, list_i);
            delete ppic;
            continue;
        } else if (ppiclist->types[list_i] == IMAGE_TEXTURE) {
            add_texture(ppic, ppiclist, list_i);
            // Keep ppic
            continue;
        } else if (ppiclist->types[list_i] == IMAGE_MASK) {
            add_mask(ppic, ppiclist, list_i);
            // ppic deleted by above function
            continue;
        }
        ERROR_CORRUPT;
    }

    // EOF
    int eof = 0;
    if (fread(&eof, 1, sizeof(eof), h) != sizeof(eof)) {
        ERROR_CORRUPT;
    }
    if (eof != LGR_FILE_MAGIC_NUMBER) {
        ERROR_CORRUPT;
    }
    fclose(h);

    // Assert 2+ textures
    if (texture_count < 2) {
        external_error("There must be at least two textures in LGR file!", lgrname);
    }

    // Assert bike, qflag, qkiller, qexit, qframe, qcolors existance
    ASSERT_FILE(bike1.pbody, "q1body.pcx");
    ASSERT_FILE(bike1.pthigh, "q1thigh.pcx");
    ASSERT_FILE(bike1.pleg, "q1leg.pcx");
    ASSERT_FILE(pq1bike, "q1bike.pcx");
    ASSERT_FILE(bike1.pwheel, "q1wheel.pcx");
    ASSERT_FILE(bike1.psusp1, "q1susp1.pcx");
    ASSERT_FILE(bike1.psusp2, "q1susp2.pcx");
    ASSERT_FILE(bike1.pforarm, "q1forarm.pcx");
    ASSERT_FILE(bike1.pup_arm, "q1up_arm.pcx");
    ASSERT_FILE(bike1.phead, "q1head.pcx");

    ASSERT_FILE(bike2.pbody, "q2body.pcx");
    ASSERT_FILE(bike2.pthigh, "q2thigh.pcx");
    ASSERT_FILE(bike2.pleg, "q2leg.pcx");
    ASSERT_FILE(pq2bike, "q2bike.pcx");
    ASSERT_FILE(bike2.pwheel, "q2wheel.pcx");
    ASSERT_FILE(bike2.psusp1, "q2susp1.pcx");
    ASSERT_FILE(bike2.psusp2, "q2susp2.pcx");
    ASSERT_FILE(bike2.pforarm, "q2forarm.pcx");
    ASSERT_FILE(bike2.pup_arm, "q2up_arm.pcx");
    ASSERT_FILE(bike2.phead, "q2head.pcx");

    ASSERT_FILE(pflag, "qflag.pcx");

    ASSERT_FILE(pkiller, "qkiller.pcx");
    ASSERT_FILE(pexit, "qexit.pcx");

    ASSERT_FILE(pframe, "qframe.pcx");
    ASSERT_FILE(pqcolors, "qcolors.pcx");

    // Create the bike affine_pic
    chop_bike(pq1bike, &bike1);
    delete pq1bike;
    chop_bike(pq2bike, &bike2);
    delete pq2bike;

    // Parse QCOLORS
    minimap_foreground_palette_id[0] = pqcolors->gpixel(6, 6);
    minimap_background_palette_id[0] = pqcolors->gpixel(6, 18);
    minimap_border_palette_id = pqcolors->gpixel(6, 30);
    minimap_bike1_palette_id = pqcolors->gpixel(6, 54);
    minimap_bike2_palette_id = pqcolors->gpixel(6, 66);
    minimap_exit_palette_id[0] = pqcolors->gpixel(6, 78);
    minimap_food_palette_id = pqcolors->gpixel(6, 90);
    minimap_killer_palette_id[0] = pqcolors->gpixel(6, 102);
    delete pqcolors;

    // Horizontally extend some QCOLORS
    minimap_exit_palette_id[2] = minimap_exit_palette_id[1] = minimap_exit_palette_id[0];
    minimap_killer_palette_id[2] = minimap_killer_palette_id[1] = minimap_killer_palette_id[0];
    for (int i = 1; i < SCREEN_WIDTH; i++) {
        minimap_foreground_palette_id[i] = minimap_foreground_palette_id[0];
        minimap_background_palette_id[i] = minimap_background_palette_id[0];
    }

    // Horizontally tile textures to a width of 600+
    for (int i = 0; i < texture_count; i++) {
        texture* ptexture = &textures[i];
        if (!ptexture->ppic) {
            internal_error("iuo4gt");
        }
        ptexture->original_width = ptexture->ppic->getxsize();
        if (ptexture->ppic->getxsize() >= LGR_TEXTURE_MINIMUM_WIDTH) {
            continue;
        }
        int repeats = 1;
        while (ptexture->ppic->getxsize() * repeats < LGR_TEXTURE_MINIMUM_WIDTH) {
            repeats += 1;
        }
        pic8* ppic_tiled = new pic8(ptexture->ppic->getxsize() * repeats, ptexture->ppic->getysize());
        for (int j = 0; j < repeats; j++) {
            blit8(ppic_tiled, ptexture->ppic, ptexture->ppic->getxsize() * j, 0);
        }
        delete ptexture->ppic;
        ptexture->ppic = ppic_tiled;
    }

    // Sort pictures using bubble sort - TODO not very efficient
    for (int i = 0; i < picture_count + 2; i++) {
        for (int j = 0; j < picture_count - 1; j++) {
            if (strcmpi(pictures[j].name, pictures[j + 1].name) == 0) {
                external_error("Picture name is duplicated in LGR file!: ", pictures[j].name);
            }
            if (strcmpi(pictures[j].name, pictures[j + 1].name) > 0) {
                picture tmp;
                tmp = pictures[j];
                pictures[j] = pictures[j + 1];
                pictures[j + 1] = tmp;
            }
        }
    }

    // Sort masks using bubble sort - TODO not very efficient
    for (int i = 0; i < mask_count + 2; i++) {
        for (int j = 0; j < mask_count - 1; j++) {
            if (strcmpi(masks[j].name, masks[j + 1].name) == 0) {
                external_error("Mask name is duplicated in LGR file!: ", masks[j].name);
            }
            if (strcmpi(masks[j].name, masks[j + 1].name) > 0) {
                mask tmp;
                tmp = masks[j];
                masks[j] = masks[j + 1];
                masks[j + 1] = tmp;
            }
        }
    }

    // Sort textures, with QGRASS at the very end, using bubble sort - TODO not very efficient
    for (int i = 0; i < texture_count + 2; i++) {
        for (int j = 0; j < texture_count - 1; j++) {
            if (strcmpi(textures[j].name, textures[j + 1].name) == 0) {
                external_error("Texture name is duplicated in LGR file!: ", textures[j].name);
            }
            if (strcmpi(textures[j + 1].name, "qgrass") == 0) {
                continue;
            }
            if (strcmpi(textures[j].name, textures[j + 1].name) > 0 || strcmpi(textures[j].name, "qgrass") == 0) {
                texture tmp;
                tmp = textures[j];
                textures[j] = textures[j + 1];
                textures[j + 1] = tmp;
            }
        }
    }

    // Cleanup
    delete ppiclist;
    if (PictureBuffer) {
        delete PictureBuffer;
        PictureBuffer = nullptr;
    }

    // Editor picture selection initialization
    selected_picture_name[0] = 0;
    selected_mask_name[0] = 0;
    selected_texture_name[0] = 0;

    // Count food
    food_anim_count = 0;
    for (int i = 0; i < LGR_QFOOD_MAX; i++) {
        if (foods[i] == nullptr) {
            break;
        }
        food_anim_count = i + 1;
    }
    if (food_anim_count < 1) {
        external_error("Picture is missing from LGR file:", "qfood1.pcx", filename);
    }

    // Check grass
    has_grass = true;
    if (get_texture_index("qgrass") < 0 || pgrass->length < 2) {
        has_grass = false;
    }
}

static void delete_bike_pictures(bike_pictures* pbp) {
    if (!pbp->pbody || !pbp->pthigh || !pbp->pleg || !pbp->pbike_part1 || !pbp->pbike_part2 || !pbp->pbike_part3 ||
        !pbp->pbike_part4 || !pbp->pwheel || !pbp->psusp1 || !pbp->psusp2 || !pbp->pforarm || !pbp->pup_arm ||
        !pbp->phead) {
        internal_error("delete_bike_pictures missing affine_pic!");
    }
    delete pbp->pbody;
    delete pbp->pthigh;
    delete pbp->pleg;
    delete pbp->pbike_part1;
    delete pbp->pbike_part2;
    delete pbp->pbike_part3;
    delete pbp->pbike_part4;
    delete pbp->pwheel;
    delete pbp->psusp1;
    delete pbp->psusp2;
    delete pbp->pforarm;
    delete pbp->pup_arm;
    delete pbp->phead;
}

lgrfile::~lgrfile() {
    for (int i = 0; i < picture_count; i++) {
        if (pictures[i].compressed_data == nullptr) {
            internal_error("pictures[i].compressed_data == nullptr");
        }
        delete pictures[i].compressed_data;
        pictures[i].compressed_data = nullptr;
    }
    for (int i = 0; i < mask_count; i++) {
        if (masks[i].compressed_data == nullptr) {
            internal_error("masks[i].compressed_data == nullptr");
        }
        delete masks[i].compressed_data;
        masks[i].compressed_data = nullptr;
    }
    for (int i = 0; i < texture_count; i++) {
        if (textures[i].ppic == nullptr) {
            internal_error("textures[i].ppic == nullptr");
        }
        delete textures[i].ppic;
        textures[i].ppic = nullptr;
    }
    if (!pgrass) {
        internal_error("!pgrass");
    }
    delete pgrass;
    pgrass = nullptr;

    texture_count = 0;
    mask_count = 0;
    picture_count = 0;

    if (!dd_palette || !palette || !timer_palette_map) {
        internal_error("lgrfile::~lgrfile missing palette data!");
    }
    delete dd_palette;
    delete palette;
    delete timer_palette_map;
    dd_palette = nullptr;
    palette = nullptr;
    timer_palette_map = nullptr;

    delete_bike_pictures(&bike1);
    delete_bike_pictures(&bike2);

    if (!pflag || !pframe) {
        internal_error("!pflag || !pframe!");
    }
    delete pflag;
    delete pframe;
    pflag = nullptr;
    pframe = nullptr;

    if (!pkiller || !pexit) {
        internal_error("lgrfile::~lgrfile !pkiller || !pexit");
    }
    delete pkiller;
    delete pexit;
    pexit = nullptr;
    pkiller = nullptr;

    food_anim_count = 0;
    for (int i = 0; i < LGR_QFOOD_ARRAY_SIZE; i++) {
        if (foods[i]) {
            delete foods[i];
            foods[i] = nullptr;
        }
    }

    if (pbackground) {
        delete pbackground;
        pbackground = nullptr;
    }
    if (pforeground) {
        delete pforeground;
        pforeground = nullptr;
    }
}

// Create a default texture picture, horizontally tiled to the screen width
static pic8* generate_default_texture(texture* pt) {
    int original_width = pt->original_width;
    int count = 1;
    while (count * original_width < SCREEN_WIDTH) {
        count += 1;
    }
    count += 1;
    pic8* ppic_new = new pic8(count * original_width, pt->ppic->getysize());
    for (int i = 0; i < count; i++) {
        blit8(ppic_new, pt->ppic, original_width * i, 0);
    }
    return ppic_new;
}

// Reload default textures into LGR, horizontally tiled to the screen width
void lgrfile::reload_default_textures() {
    if (Ptop->foreground_name[0] == 0 || Ptop->background_name[0] == 0) {
        internal_error("Ptop->foreground_name[0] == 0 || Ptop->background_name[0] == 0");
    }

    // Recreate background texture
    if (strcmpi(background_name, Ptop->background_name) != 0) {
        strcpy(background_name, Ptop->background_name);
        delete pbackground;
        pbackground = nullptr;
        int background_index = get_texture_index(background_name);
        if (background_index < 0) {
            internal_error("reload_default_textures background_index < 0");
        }
        texture* ptexture = &textures[background_index];
        background_original_width = ptexture->original_width;
        pbackground = generate_default_texture(ptexture);
    }

    // Recreate foreground texture
    if (strcmpi(foreground_name, Ptop->foreground_name) != 0) {
        strcpy(foreground_name, Ptop->foreground_name);
        delete pforeground;
        pforeground = nullptr;
        int foreground_index = get_texture_index(foreground_name);
        if (foreground_index < 0) {
            internal_error("reload_default_textures foreground_index < 0");
        }
        // OBJDIFF: insignificant - wrong register used
        texture* ptexture = &textures[foreground_index];
        foreground_original_width = ptexture->original_width;
        pforeground = generate_default_texture(ptexture);
    }
}

// Get picture index
int lgrfile::get_picture_index(const char* name) {
    if (name[0] == 0) {
        return -1;
    }
    for (int i = 0; i < picture_count; i++) {
        if (strcmpi(pictures[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

// Get mask index
int lgrfile::get_mask_index(const char* name) {
    if (name[0] == 0) {
        return -1;
    }
    for (int i = 0; i < mask_count; i++) {
        if (strcmpi(masks[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

// Get texture index
int lgrfile::get_texture_index(const char* name) {
    if (name[0] == 0) {
        return -1;
    }
    for (int i = 0; i < texture_count; i++) {
        if (strcmpi(textures[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}