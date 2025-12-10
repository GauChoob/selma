#include "piclist.h"
#include "w_v.h"
#include "all.h"

#define PICLIST_READ_ERROR external_error("Cannot read pictures.lst information!")

piclist::piclist(FILE* h) {
    int version = 0;
    if (fread(&version, 1, sizeof(int), h) != sizeof(int)) {
        PICLIST_READ_ERROR;
    }
    if (version != 1002) {
        external_error("In LGR file the pictures.lst information has illegal version!");
    }
    if (fread(&length, 1, sizeof(length), h) != sizeof(length)) {
        PICLIST_READ_ERROR;
    }
    if (fread(&names, 1, length * sizeof(names[0]), h) != length * sizeof(names[0])) {
        PICLIST_READ_ERROR;
    }
    if (fread(&types, 1, length * sizeof(types[0]), h) != length * sizeof(types[0])) {
        PICLIST_READ_ERROR;
    }
    if (fread(&distances, 1, length * sizeof(distances[0]), h) != length * sizeof(distances[0])) {
        PICLIST_READ_ERROR;
    }
    if (fread(&clippings, 1, length * sizeof(clippings[0]), h) != length * sizeof(clippings[0])) {
        PICLIST_READ_ERROR;
    }
    if (fread(&transparencies, 1, length * sizeof(transparencies[0]), h) != length * sizeof(transparencies[0])) {
        PICLIST_READ_ERROR;
    }
}

int piclist::get_index(const char* name) {
    for (int i = 0; i < length; i++) {
        if (strcmpi(names[i], name) == 0) {
            return i;
        }
    }
    return -1;
}