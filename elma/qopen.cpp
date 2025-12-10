#include "qopen.h"
#include "w_v.h"
#include "all.h"

// .res handler

struct res_header {
    char filename[16]; // Filename
    int length;        // Length of file
    int start;         // Offset to file in .res
};

#define RES_MAX_FILES 150
#define RES_MAGIC_NUMBER 1347839

static bool QOpenInitialized = false;
static bool UseResFile = true;
static char ResFilename[] = "elma.res";

static res_header* ResFileHeaders = nullptr;
static int FileCount = 0;

#define MAX_HANDLES 3
static int HandleCount = 0;
static FILE* Handles[MAX_HANDLES];
static int HandleStart[MAX_HANDLES];

// Decrypt
static void decrypt_res_headers() {
    short a = 23, b = 9982, c = 3391;

    if (!ResFileHeaders) {
        internal_error("decrypt_res_headers !ResFileHeaders!");
    }
    int res_header_size = sizeof(res_header);
    for (int i = 0; i < RES_MAX_FILES; i++) {
        unsigned char* pc = (unsigned char*)(&ResFileHeaders[i]);
        for (int j = 0; j < res_header_size; j++) {
            pc[j] ^= a;
            a %= c;
            b += a * c;
            a = 31 * b + c;
        }
    }
}

// Initialize
void qopen_init() {
    if (QOpenInitialized) {
        internal_error("qopen_init already inited!");
    }
    QOpenInitialized = true;

    UseResFile = true;
    if (access("files.inf", 0) == 0) {
        UseResFile = false;
    }

    if (!UseResFile) {
        return;
    }

    ResFileHeaders = new res_header[RES_MAX_FILES];
    if (!ResFileHeaders) {
        external_error("qopen_init memory!");
    }
    FILE* h = fopen(ResFilename, "rb");
    if (!h) {
        external_error("Missing file!: ", ResFilename);
    }

    if (fread(&FileCount, 1, 4, h) != 4) {
        internal_error("qopen_init failed to read file!");
    }
    if (FileCount <= 0 || FileCount > RES_MAX_FILES) {
        internal_error("FileCount <= 0 || FileCount > RES_MAX_FILES!");
    }
    unsigned int header_length = sizeof(res_header[RES_MAX_FILES]);
    if (header_length > 64000) {
        internal_error("qopen_init res_header[RES_MAX_FILES] too big!");
    }
    if (fread(ResFileHeaders, 1, unsigned(header_length), h) != header_length) {
        internal_error("qopen_init failed to read file!");
    }
    decrypt_res_headers();

    int magicnumber = 0;
    if (fread(&magicnumber, 1, 4, h) != 4) {
        internal_error("qopen_init failed to read file!");
    }
    if (magicnumber != RES_MAGIC_NUMBER) {
        internal_error("qopen_init magic number!");
    }

    fclose(h);
}

// Open a file from .res
FILE* qopen(const char* filename, const char* mode) {
    if (!QOpenInitialized) {
        internal_error("qopen not initialized!");
    }
    // Only allow a max of MAX_HANDLES simultaneous handles
    if (HandleCount == MAX_HANDLES) {
        internal_error("qopen HandleCount == MAX_HANDLES!");
    }
    if (strcmp(mode, "rb") != 0 && strcmp(mode, "rt")) {
        internal_error("qopen invalid mode!: ", filename);
    }

    if (UseResFile) {
        for (int i = 0; i < FileCount; i++) {
            if (strcmpi(filename, ResFileHeaders[i].filename) == 0) {
                Handles[HandleCount] = fopen(ResFilename, mode);
                HandleStart[HandleCount] = i;
                if (!Handles[HandleCount]) {
                    internal_error("Failed to fopen handle for: ", ResFilename);
                }
                if (fseek(Handles[HandleCount], ResFileHeaders[i].start, SEEK_SET) != 0) {
                    internal_error("Failed to fseek in qopen!");
                }

                HandleCount++;
                return Handles[HandleCount - 1];
            }
        }
        internal_error("qopen could not find file!: ", filename);
        return nullptr;
    } else {
        HandleCount++;
        char tmp[30] = "files\\";
        if (strlen(filename) > 12 || filename[0] == '.') {
            internal_error("filename invalid in qopen!: ", filename);
        }
        strcat(tmp, filename);
        return fopen(tmp, mode);
    }
}

// Close a file from .res
void qclose(FILE* h) {
    if (!QOpenInitialized) {
        internal_error("qclose not initialized!");
    }
    if (!HandleCount) {
        internal_error("qclose !HandleCount!");
    }
    if (UseResFile) {
        for (int i = 0; i < HandleCount; i++) {
            if (Handles[i] == h) {
                fclose(h);
                for (int j = i; j < HandleCount - 1; j++) {
                    Handles[j] = Handles[j + 1];
                    HandleStart[j] = HandleStart[j + 1];
                }
                HandleCount--;
                return;
            }
        }
        internal_error("qclose could not find h!");
    } else {
        HandleCount--;
        fclose(h);
    }
}

// Seek a file
int qseek(FILE* h, int offset, int whence) {
    if (whence != SEEK_SET && whence != SEEK_END && whence != SEEK_CUR) {
        internal_error("whence != SEEK_SET && whence != SEEK_END && whence != SEEK_CUR!");
    }
    if (UseResFile) {
        for (int i = 0; i < HandleCount; i++) {
            if (Handles[i] == h) {
                int index = HandleStart[i];
                if (whence == SEEK_SET) {
                    return fseek(Handles[i], ResFileHeaders[index].start + offset, SEEK_SET);
                }
                if (whence == SEEK_END) {
                    return fseek(Handles[i], ResFileHeaders[index].start + ResFileHeaders[index].length + offset,
                                 SEEK_SET);
                }
                return fseek(Handles[i], offset, SEEK_CUR);
            }
        }
        internal_error("qseek could not find h!");
        return -1;
    } else {
        return fseek(h, offset, whence);
    }
}
