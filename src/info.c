#include "funcs.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int readInfoHeader(char *filename) {
  int fd = open(filename, O_RDONLY);
  if (fd == -1) { // kommen von der Kommandozeile.
    perror("Error: Could not open file");
    return EXIT_FAILURE;
  }

  // Read both headers directly into the structs.
  FileHeader fh;
  InfoHeader ih;
  if (read(fd, &fh, sizeof(fh)) != sizeof(fh) ||
      read(fd, &ih, sizeof(ih)) != sizeof(ih)) {
    fprintf(stderr, "Error: File is too short for a bitmap header\n");
    close(fd);
    return EXIT_FAILURE;
  }

  if (fh.signature != 0x4D42) {
    fprintf(stderr, "Error: Not a bitmap (signature is not BM)\n");
    close(fd);
    return EXIT_FAILURE;
  }

  printf("File size:      %u bytes\n", fh.fileSize);
  printf("Data offset:    %u\n", fh.dataOffset);
  printf("Header size:    %u\n", ih.headerSize);
  printf("Width x height: %d x %d\n", ih.width, ih.height);
  printf("Bits per pixel: %u\n", ih.bitsPerPixel);
  printf("Compression:    %u\n", ih.compression);

  if (ih.bitsPerPixel != 24) {
    fprintf(stderr, "This example only shows pixels of 24 bit bitmaps\n");
    close(fd);
    return EXIT_SUCCESS;
  }

  // Every row is padded to a multiple of 4 bytes.
  int stride = (ih.width * 3 + 3) / 4 * 4;
  printf("Stride:         %d bytes (%d padding bytes per row)\n", stride,
         stride - ih.width * 3);

  // Do not assume the pixel data starts right after the headers:
  // jump to the offset given in the file header.
  if (lseek(fd, fh.dataOffset, SEEK_SET) == -1) {
    perror("Error: lseek failed");
    close(fd);
    return EXIT_FAILURE;
  }

  uint8_t *row = malloc(stride);
  if (row == NULL) {
    fprintf(stderr, "Error: Out of memory\n");
    close(fd);
    return EXIT_FAILURE;
  }

  // The first row in the file is the bottom row of the image
  // (if the height is positive). Colors are stored as B, G, R.
  if (read(fd, row, stride) != stride) {
    fprintf(stderr, "Error: Could not read the first pixel row\n");
    free(row);
    close(fd);
    return EXIT_FAILURE;
  }

  printf("Bottom left pixel:  R=%3u G=%3u B=%3u\n", row[2], row[1], row[0]);
  int last = (ih.width - 1) * 3;
  printf("Bottom right pixel: R=%3u G=%3u B=%3u\n", row[last + 2],
         row[last + 1], row[last]);

  free(row);
  close(fd);
  return EXIT_SUCCESS;
}
