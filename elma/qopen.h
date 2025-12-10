#pragma once

#include <cstdio>

FILE* qopen(const char* filename, const char* mode);
void qclose(FILE* h);
int qseek(FILE* h, int offset, int whence);
void qopen_init();
