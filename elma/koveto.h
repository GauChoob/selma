#pragma once

class pic8;
class polygon;
class vect2;

#define GRASS_MAX_LENGTH 100

/* Unordered list of QUP/QDOWN pictures from an lgr file. */
class grass {
  public:
    int length;                       // Total number of Pictures
    pic8* pictures[GRASS_MAX_LENGTH]; // QUP/DOWN pictures
    bool is_up[GRASS_MAX_LENGTH];     // 1 if QUP_, 0 if QDOWN_

    grass();
    ~grass();
    void add_grass(pic8* ppic, bool up);
};

bool create_grass_polygon_heightmap(polygon* ppoly, int* heightmap, int* pheightmap_length, int* px0,
                                    int allocated_heightmap_length, vect2* porigin);