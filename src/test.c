#include "funcs.h"
//
static uint8_t toLevel(uint8_t value, uint k) { return value >> (8 - k); }

// Schreibt ein 8-Bit-BMP mit Palette.
// fd_in/fd_out sind bereits geoeffnet, Header des Eingabebilds sind gelesen.
int writeBmp8(int fd_in, int fd_out, const FileHeader *in_fh,
              const InfoHeader *in_ih, uint k) {
  uint32_t entries = 1u << (3 * k); // k=2 -> 64
  uint32_t levels = (1u << k) - 1;  // hoechste Stufe, k=2 -> 3
  uint32_t width = in_ih->width;
  uint32_t height = in_ih->height < 0 ? -in_ih->height : in_ih->height;

  uint32_t in_stride = (width * 3 + 3) / 4 * 4;
  uint32_t out_stride = (width * 1 + 3) / 4 * 4; // 8 Bit = 1 Byte pro Pixel

  // Header anpassen
  FileHeader out_fh = *in_fh;
  InfoHeader out_ih = *in_ih;
  out_fh.dataOffset = sizeof(FileHeader) + sizeof(InfoHeader) + entries * 4;
  out_fh.fileSize = out_fh.dataOffset + out_stride * height;
  out_ih.bitsPerPixel = 8;
  out_ih.colorsUsed = entries;
  out_ih.imageSize = out_stride * height;

  if (write(fd_out, &out_fh, sizeof(out_fh)) != sizeof(out_fh) ||
      write(fd_out, &out_ih, sizeof(out_ih)) != sizeof(out_ih)) {
    return Error("Error: write failed", fd_in, fd_out);
  }

  // Palette: alle moeglichen Kombinationen, Eintrag = B, G, R, 0
  for (uint32_t i = 0; i < entries; i++) {
    uint32_t r = (i >> (2 * k)) & levels;
    uint32_t g = (i >> k) & levels;
    uint32_t b = i & levels;
    uint8_t entry[4] = {b * 255 / levels, g * 255 / levels, r * 255 / levels,
                        0};
    if (write(fd_out, entry, 4) != 4) {
      return Error("Error: write failed", fd_in, fd_out);
    }
  }

  // Pixeldaten zeilenweise (Reihenfolge bleibt wie in der Datei: bottom-up)
  uint8_t *in_row = malloc(in_stride);
  uint8_t *out_row = calloc(out_stride, 1); // Padding bleibt 0
  if (!in_row || !out_row) {
    free(in_row);
    free(out_row);
    return Error("Error: malloc failed", fd_in, fd_out);
  }

  if (lseek(fd_in, in_fh->dataOffset, SEEK_SET) == -1) {
    free(in_row);
    free(out_row);
    return Error("Error: lseek failed", fd_in, fd_out);
  }

  for (uint32_t y = 0; y < height; y++) {
    if (read(fd_in, in_row, in_stride) != (ssize_t)in_stride) {
      free(in_row);
      free(out_row);
      return Error("Error: read failed", fd_in, fd_out);
    }
    for (uint32_t x = 0; x < width; x++) {
      // In der Datei liegt jedes Pixel als B, G, R
      uint8_t b = toLevel(in_row[x * 3 + 0], k);
      uint8_t g = toLevel(in_row[x * 3 + 1], k);
      uint8_t r = toLevel(in_row[x * 3 + 2], k);
      out_row[x] = (r << (2 * k)) | (g << k) | b;
    }
    if (write(fd_out, out_row, out_stride) != (ssize_t)out_stride) {
      free(in_row);
      free(out_row);
      return Error("Error: write failed", fd_in, fd_out);
    }
  }

  free(in_row);
  free(out_row);
  return EXIT_SUCCESS;
}
