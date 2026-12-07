#include "funcs.h"
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

u_int8_t unpack(Color color, int k) {
  uint8_t mask = (1u << k) - 1;

  u_int8_t r = color.r & mask;
  u_int8_t b = color.b & mask;
  u_int8_t g = color.g & mask;

  return (b << k * 2 | g << k | r);
}
int createPallete(BmpFile *input_file, BmpFile *output_file, uint k) {
  char bits_per_pixel = 4 * k;
  uint pallete_size = 1u << bits_per_pixel;
  uint pallete_mem_size = sizeof(PalleteColor) * pallete_size;

  PalleteColor *pallete = malloc(pallete_mem_size);
  for (int i = 0; i < pallete_size; i++) {
    uint8_t mask = (1u << k) - 1;
    uint8_t b = (i >> k * 2) & mask;
    uint8_t g = (i >> k) & mask;
    uint8_t r = i & mask;

    uint8_t B = (b * 0xFF) / mask;
    uint8_t G = (g * 0xFF) / mask;
    uint8_t R = (r * 0xFF) / mask;

    PalleteColor color = (PalleteColor){B, G, R, 0x00};
    pallete[i] = color;
  }

  uint32_t output_stride =
      (output_file->ih.width * bits_per_pixel + 31) / 32 * 4;

  output_file->ih.imageSize = output_file->ih.height * output_stride;
  output_file->ih.bitsPerPixel = bits_per_pixel;
  output_file->ih.colorsUsed = pallete_size;
  output_file->fh.dataOffset =
      sizeof(FileHeader) + sizeof(InfoHeader) + pallete_mem_size;
  output_file->fh.fileSize =
      output_file->fh.dataOffset + output_file->ih.imageSize;

  if (writeHeader(output_file) != EXIT_SUCCESS) {
    free(pallete);
    close(input_file->fd);
    return EXIT_FAILURE;
  }

  if (lseek(output_file->fd, sizeof(FileHeader) + sizeof(InfoHeader),
            SEEK_SET) == -1) {
    free(pallete);
    return errorAndClose("Error: lseek failed\n", input_file->fd,
                         output_file->fd);
  }

  if (write(output_file->fd, pallete, pallete_mem_size) != pallete_mem_size) {
    free(pallete);
    return errorAndClose("Error: lseek failed\n", output_file->fd,
                         input_file->fd);
  }
  free(pallete);

  return EXIT_SUCCESS;
}

int writeK1Body(BmpFile *input_file, BmpFile *output_file, uint k) {
  char bits_per_pixel = 4 * k;

  int input_stride = (input_file->ih.width * 3 + 3) / 4 * 4;
  int bytes_per_row = (output_file->ih.width + 1) / 2;

  uint32_t output_stride =
      (output_file->ih.width * bits_per_pixel + 31) / 32 * 4;
  int padding = output_stride - bytes_per_row;

  Color read_buffer;
  char zero = 0;

  for (int y = 0; y < output_file->ih.height; y++) {

    if (lseek(input_file->fd, input_file->fh.dataOffset + (input_stride * y),
              SEEK_SET) == -1) {
      return errorAndClose("Error: lseek failed\n", output_file->fd,
                           input_file->fd);
    }

    for (int x = 0; x < output_file->ih.width / 2; x++) {
      // read first nibble
      if (read(input_file->fd, &read_buffer, sizeof(Color)) != sizeof(Color)) {
        return errorAndClose("Error: read failed", output_file->fd,
                             input_file->fd);
      }
      // 0xxx0000
      char index = unpack(read_buffer, k) << 4;

      if (read(input_file->fd, &read_buffer, sizeof(Color)) != sizeof(Color)) {
        return errorAndClose("Error: read failed", output_file->fd,
                             input_file->fd);
      }

      index = index | unpack(read_buffer, k);

      if (write(output_file->fd, &index, 1) == -1) {
        return errorAndClose("Error: wrie failed\n", output_file->fd,
                             input_file->fd);
      }
    }

    // add last nibble if uneaven
    if (output_file->ih.width % 2) {
      if (read(input_file->fd, &read_buffer, sizeof(Color)) != sizeof(Color)) {
        return errorAndClose("Error: read failed", output_file->fd,
                             input_file->fd);
      }

      char index = unpack(read_buffer, k) << 4;

      if (write(output_file->fd, &index, 1) == -1) {
        return errorAndClose("Error: wrie failed\n", output_file->fd,
                             input_file->fd);
      }
    }

    for (uint p = 0; p < padding; p++) {
      if (write(output_file->fd, &zero, 1) == -1) {
        return errorAndClose("Error: wrie failed\n", output_file->fd,
                             input_file->fd);
      }
    }
  }

  return EXIT_SUCCESS;
}

int writeK2Body(BmpFile *input_file, BmpFile *output_file, uint k) {
  uint8_t bits_per_pixel = 4 * k;

  uint32_t output_stride =
      (output_file->ih.width * bits_per_pixel + 31) / 32 * 4;

  int input_stride = (input_file->ih.width * 3 + 3) / 4 * 4;

  int padding = output_stride - output_file->ih.width;

  Color read_buffer;
  char zero = 0;

  for (int y = 0; y < output_file->ih.height; y++) {
    if (lseek(input_file->fd, input_file->fh.dataOffset + (input_stride * y),
              SEEK_SET) == -1) {
      return errorAndClose("Error: lseek failed\n", input_file->fd,
                           output_file->fd);
    }

    for (int x = 0; x < output_file->ih.width; x++) {
      if (read(input_file->fd, &read_buffer, sizeof(Color)) != sizeof(Color)) {
        return errorAndClose("Error: read failed", input_file->fd,
                             output_file->fd);
      }
      // 00xxxxxx
      uint8_t index = unpack(read_buffer, k);

      if (write(output_file->fd, &index, 1) == -1) {
        return errorAndClose("Error: wrie failed\n", input_file->fd,
                             output_file->fd);
      }
    }

    for (uint p = 0; p < padding; p++) {
      if (write(output_file->fd, &zero, 1) == -1) {
        return errorAndClose("Error: wrie failed\n", input_file->fd,
                             output_file->fd);
      }
    }
  }
  return EXIT_SUCCESS;
}

int writeKBody(BmpFile *input_file, BmpFile *output_file, uint k) {

  int stripe = (input_file->ih.width * sizeof(Color) + 3) / 4 * 4;
  int padding = stripe - input_file->ih.width * sizeof(Color);

  char zero = 0;
  Color read_buffer;
  for (int y = 0; y < input_file->ih.height; y++) {

    if (lseek(input_file->fd, input_file->fh.dataOffset + (stripe * y),
              SEEK_SET) == -1) {
      return errorAndClose("Error: lseek failed\n", output_file->fd,
                           output_file->fd);
    }

    for (int x = 0; x < input_file->ih.width; x++) {

      if (read(input_file->fd, &read_buffer, sizeof(Color)) != sizeof(Color)) {
        return errorAndClose("Error: read failed", output_file->fd,
                             output_file->fd);
      } //((1u << k) - 1) == 2**k -1
      uint8_t mask = (1u << k) - 1;

      read_buffer.r = (read_buffer.r & mask) << (8 - k);
      read_buffer.g = (read_buffer.g & mask) << (8 - k);
      read_buffer.b = (read_buffer.b & mask) << (8 - k);

      if (write(output_file->fd, &read_buffer, sizeof(Color)) == -1) {
        return errorAndClose("Error: wrie failed\n", output_file->fd,
                             output_file->fd);
      }
    }

    for (int p = 0; p < padding; p++) {
      if (write(output_file->fd, &zero, 1) == -1) {
        return errorAndClose("Error: wrie failed\n", output_file->fd,
                             output_file->fd);
      }
    }
  }
  return EXIT_SUCCESS;
}

int reveal(char *input_file_path, char *output_file_path) {

  BmpFile input_file;
  if (openBmpFile(&input_file, input_file_path) != EXIT_SUCCESS) {
    return EXIT_FAILURE;
  }

  // uint32_t mark = (char)'S' << 24 | (char)'G' << 16 | (uint16_t)k;
  char S = input_file.fh.reserved >> 24;
  char G = input_file.fh.reserved >> 16;
  uint16_t k = input_file.fh.reserved & 0xFFFF;

  if (S != 'S' || G != 'G') {
    close(input_file.fd);
    return EXIT_FAILURE;
  }

  BmpFile output_file;
  if (copyAndCreateFile(&output_file, &input_file, output_file_path) !=
      EXIT_SUCCESS) {
    close(input_file.fd);
    return EXIT_FAILURE;
  }

  // Totally normal file hehehe
  output_file.fh.reserved = 0;

  switch (k) {
  case 1:
    if (createPallete(&input_file, &output_file, k) != EXIT_SUCCESS) {
      return errorAndClose("Error creating palette", input_file.fd,
                           output_file.fd);
    }
    if (writeK1Body(&input_file, &output_file, k) != EXIT_SUCCESS) {
      return errorAndClose("Error writing body", input_file.fd, output_file.fd);
    };
    break;

  case 2:
    if (createPallete(&input_file, &output_file, k) != EXIT_SUCCESS) {
      return errorAndClose("Error creating palette", input_file.fd,
                           output_file.fd);
    }
    if (writeK2Body(&input_file, &output_file, k) != EXIT_SUCCESS) {
      return errorAndClose("Error writing body", input_file.fd, output_file.fd);
    };
    break;
  default:

    break;
  }

  close(output_file.fd);
  close(input_file.fd);
  return EXIT_SUCCESS;
}
