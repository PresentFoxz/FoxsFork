#ifndef FOX_LIBRARY_H
#define FOX_LIBRARY_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "fox_lut.h"
#include "fox_fixed.h"

#include "cnfs.h"
#include "swadge.h"

typedef struct {
    const uint8_t* data;
    size_t size;
    size_t position;
} FileType;
typedef paletteColor_t Pixel_t;

static inline void* fox_realloc(void* ptr, size_t size) { return heap_caps_realloc(ptr, size, MALLOC_CAP_SPIRAM); }
static inline void* fox_malloc(size_t size) { return heap_caps_malloc(size, MALLOC_CAP_SPIRAM); }
static inline void fox_free(void* ptr) { heap_caps_free(ptr); }

extern const int MAIN_SCREEN_W;
extern const int MAIN_SCREEN_H;
extern const int SCREEN_W;
extern const int SCREEN_H;

extern Pixel_t *screenBuffer;
extern Pixel_t *mainBuffer;
extern int interlace;
extern int interlaceAmt;
extern bool canInterlace;
extern float *zBuffer;

#define DEG2RAD(x) ((x) * 0.0174532925f)

static inline float fastsqrt(float x) {
    union { float f; uint32_t i; } conv = { x };
    conv.i = 0x5f3759df - (conv.i >> 1);
    float y = conv.f;
    return y * (1.5f - 0.5f * x * y * y);
}

static inline int floor_div(float v, float s) {
    float d = v / s;
    int i = (int)d;

    if (d < 0.0f && d != (float)i) { i--; }
    return i;
}

extern const char* cnfsFileNames[];

static inline FileType* fox_fopen(cnfsFileIdx_t index) {
    size_t size = 0;
    const uint8_t* data = cnfsGetFile(index, &size);
    if (!data || size == 0) return NULL;

    FileType* file = fox_malloc(sizeof(FileType));
    if (!file) return NULL;

    file->data = data;
    file->size = size;
    file->position = 0;

    return file;
}

static inline int fox_fgets(char* out, int maxLen, FileType* file) {
    if (!file || !out || maxLen <= 1) return 0;
    if (file->position >= file->size) return 0;

    int len = 0;
    while (len < maxLen - 1 && file->position < file->size) {
        char c = (char)file->data[file->position++];
        if (c == '\n') break;
        if (c != '\r') out[len++] = c;
    }

    out[len] = '\0';
    return 1;
}

static inline void fox_rewind(FileType* file) { if (file) file->position = 0; }
static inline void fox_fclose(FileType* file) { fox_free(file); }

static int fox_findModel(const char* filename, const char* cnfsFileNames[]) {
    if (!filename || !cnfsFileNames) return -1;

    for (int i = 0; i < CNFS_NUM_FILES; i++) {
        if (cnfsFileNames[i] && strcmp(filename, cnfsFileNames[i]) == 0) return i;
    } return -1;
}

#endif