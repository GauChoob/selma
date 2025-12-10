#pragma once

#include <io.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if _MSC_VER > 1900
// Fixes for modern MSVC
// Make sure you add to preprocessor definitions: _CRT_SECURE_NO_WARNINGS
// Make sure you disable Unicode
// Make sure you use the locally included direct draw header files located in lib/
// Make sure the Linker has additional dependencies (Linker/Input/Additional Dependencies)
//	local files lib/ddraw.lib;lib/dinput.lib;lib/dsound.lib;lib/dxguid.lib;
//	system file winmm.lib
// Configuration / C++ / Extra Command Line: Add "/Zc:strictStrings- /wd4996 /SAFESEH:NO"
// Make sure the Linker System Subsystem is "Windows (/SUBSYSTEM:WINDOWS)"
// Linker -> Advanced -> /SAFESEH:NO
#include <ctype.h> // tolower
#define itoa _itoa
#define strcmpi _strcmpi
#define strnicmp _strnicmp
#define strlwr _strlwr
#define access _access
#define strupr _strupr
#endif

#ifdef _DEBUG
#define TEST
#define PIC8TEST
#endif

// Some constants for our convenience in the future
#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 480

#define VERSION_STRING "1.4"
