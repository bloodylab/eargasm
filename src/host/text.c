// Keep platform headers isolated from the graphics ABI.
#ifndef __APPLE__
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include "windows/text.h"
#include "windows/accounts.h"
#else
#include "linux/text.h"
#endif
int eg_raster(const char *s, int length, int px, int bold, int width, int height, unsigned char *rgba) {
    return platform_text(s,length,px,bold,width,height,rgba);
}
#endif
