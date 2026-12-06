
#include <fcntl.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef FUNCS_H
#define FUNCS_H

// Without packing, the compiler adds padding bytes and the
// file header would be 16 instead of 14 bytes (see the exercise sheet).
#pragma pack(push, 1)
typedef struct {
  uint16_t signature; // 'B' 'M' -> 0x4D42 (little endian)
  uint32_t fileSize;
  uint32_t reserved;   // free to use, see exercise 3
  uint32_t dataOffset; // where the pixel data starts
} FileHeader;

typedef struct {
  uint32_t headerSize; // 40 for BITMAPINFOHEADER
  int32_t width;
  int32_t height; // positive: rows are stored bottom-up
  uint16_t planes;
  uint16_t bitsPerPixel;
  uint32_t compression;
  uint32_t imageSize;
  int32_t xPixelsPerMeter;
  int32_t yPixelsPerMeter;
  uint32_t colorsUsed;
  uint32_t colorsImportant;
} InfoHeader;
#pragma pack(pop)

typedef struct {
  FileHeader fh;
  InfoHeader ih;
  int fd;
} BmpFile;

typedef struct {
  uint8_t b;
  uint8_t g;
  uint8_t r;
} Color;

typedef struct {
  uint8_t b;
  uint8_t g;
  uint8_t r;
  uint8_t z;
} PalleteColor;

int readInfoHeader(char *);
int reduceImage(char *, char *, uint);
int checkfile(char *);
int resizeImage(char *, char *, uint, uint);
int hideImage(char *, char *, char *, uint);

// helper
int create_file(int *, char *);
int get_headers(int, FileHeader *, InfoHeader *);
int ErrorAndClose(char *, int, int);
int Open_bmp_file(BmpFile *, char *);
int Copy_and_create_file(BmpFile *, BmpFile *, char *);
int WriteHeader(BmpFile *);

#endif
