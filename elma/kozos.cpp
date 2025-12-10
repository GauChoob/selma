#include "kozos.h"
#include "w_v.h"
#include "all.h"

// File search

#define MAX_FILENAME_LENGTH 8

double Pi = 3.141592;
double HalfPi = Pi * 0.5;
double TwoPi = Pi * 2.0;

static bool FindInProgress = false;
static int FindSearchHandle = -1;

bool find_first(const char* filespec, char* filename) {
    if (FindInProgress || FindSearchHandle != -1) {
        internal_error("find_first");
    }
    FindInProgress = true;

    // Find a file
    _finddata_t fileinfo;
    FindSearchHandle = _findfirst(filespec, &fileinfo);
    if (FindSearchHandle == -1) {
        return true;
    }

    // Filename too long, move on to the next file
    if (strlen(fileinfo.name) <= MAX_FILENAME_LENGTH + 4) {

        // Remove the extension - TODO buggy if more than one '.' in filename
        char tmp[MAX_FILENAME_LENGTH + 4 + 8];
        strcpy(tmp, fileinfo.name);
        if (strstr(tmp, ".")) {
            strstr(tmp, ".")[0] = 0;
        }

        // Filename too long, move on to the next file
        if (strlen(tmp) <= MAX_FILENAME_LENGTH) {
            strcpy(filename, fileinfo.name);
            return false;
        }
    }
    return find_next(filename);
}

bool find_next(char* filename) {
    if (!FindInProgress || FindSearchHandle == -1) {
        internal_error("find_next");
    }
    filename[0] = 0;
    _finddata_t fileinfo;

    while (true) {
        // Find a file
        if (_findnext(FindSearchHandle, &fileinfo)) {
            return true;
        }

        // Filename too long, move on to the next file
        if (strlen(fileinfo.name) > MAX_FILENAME_LENGTH + 4) {
            continue;
        }

        // Remove the extension - TODO buggy if more than one '.' in filename
        char tmp[MAX_FILENAME_LENGTH + 4 + 8];
        strcpy(tmp, fileinfo.name);
        if (strstr(tmp, ".")) {
            strstr(tmp, ".")[0] = 0;
        }

        // Filename too long, move on to the next file
        if (strlen(tmp) <= MAX_FILENAME_LENGTH) {
            strcpy(filename, fileinfo.name);
            return false;
        }
    }
}

void find_close() {
    if (!FindInProgress) {
        internal_error("find_close");
    }
    FindInProgress = false;
    if (FindSearchHandle != -1) {
        _findclose(FindSearchHandle);
        FindSearchHandle = -1;
    }
}