#include "funcs.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

u_int8_t reduce(Color color, int k) {
  if (k > 8) {
    return 0;
  }
  char r = color.r >> (8 - k);
  char b = color.b >> (8 - k);
  char g = color.g >> (8 - k);

  return (b << k * 2 | g << k | r);
}

int case_8pallete(char *input_file_path, char *output_file_path, uint k) {
  int fd_input = open(input_file_path, O_RDONLY);
  if (fd_input == -1) {
    perror("Error: Could not open file");
    return EXIT_FAILURE;
  }
  FileHeader input_fh;
  InfoHeader input_ih;
  if (read(fd_input, &input_fh, sizeof(input_fh)) != sizeof(input_fh) ||
      read(fd_input, &input_ih, sizeof(input_ih)) != sizeof(input_ih)) {
    fprintf(stderr, "Error: File is too short for a bitmap header\n");
    close(fd_input);
    return EXIT_FAILURE;
  }
  if (input_fh.signature != 0x4D42) {
    fprintf(stderr, "Error: Not a bitmap (signature is not BM)\n");
    close(fd_input);
    return EXIT_FAILURE;
  }
  FileHeader output_fh = input_fh;
  InfoHeader output_ih = input_ih;

  char bits_per_pixel = 4;
  uint pallete_size = sizeof(PalleteColor) * 8;
  PalleteColor *pallete = malloc(pallete_size);
  for (int i = 0; i < 8; i++) {
    int b = (i >> k * 2) & 1;
    int g = (i >> k) & 1;
    int r = i & 1;

    PalleteColor color = (PalleteColor){b * 0xFF, g * 0xFF, r * 0xFF, 0x00};
    pallete[i] = color;
  }

  uint32_t output_stride = (output_ih.width * bits_per_pixel + 31) / 32 * 4;

  output_ih.imageSize = output_ih.height * output_stride;
  output_ih.bitsPerPixel = bits_per_pixel;
  output_ih.colorsUsed = 8;
  output_fh.dataOffset += pallete_size;
  output_fh.fileSize = output_fh.dataOffset + output_ih.imageSize;

  int fd_output = open(output_file_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (fd_output == -1) {
    perror("Error: Could not open file");
    close(fd_output);
    free(pallete);
    return EXIT_FAILURE;
  }

  write(fd_output, &output_fh, sizeof(FileHeader));
  write(fd_output, &output_ih, sizeof(InfoHeader));

  if (lseek(fd_output, sizeof(FileHeader) + sizeof(InfoHeader), SEEK_SET) ==
      -1) {
    free(pallete);
    return ErrorAndClose("Error: lseek failed\n", fd_input, fd_output);
  }

  if (write(fd_output, pallete, pallete_size) != pallete_size) {
    free(pallete);
    return ErrorAndClose("Error: lseek failed\n", fd_input, fd_output);
  }
  free(pallete);

  int input_stride = (input_ih.width * 3 + 3) / 4 * 4;

  int bytes_per_row = (output_ih.width + 1) / 2;
  int padding = output_stride - bytes_per_row;

  Color read_buffer;
  char zero = 0;

  for (int y = 0; y < output_ih.height; y++) {

    if (lseek(fd_input, input_fh.dataOffset + (input_stride * y), SEEK_SET) ==
        -1) {
      return ErrorAndClose("Error: lseek failed\n", fd_input, fd_output);
    }

    for (int x = 0; x < output_ih.width / 2; x++) {
      // read first nibble
      if (read(fd_input, &read_buffer, sizeof(Color)) != sizeof(Color)) {
        return ErrorAndClose("Error: read failed", fd_input, fd_output);
      }
      // 0xxx0000
      char index = reduce(read_buffer, k) << 4;

      if (read(fd_input, &read_buffer, sizeof(Color)) != sizeof(Color)) {
        return ErrorAndClose("Error: read failed", fd_input, fd_output);
      }

      // 0xxx0xxx
      index = index | reduce(read_buffer, k);

      if (write(fd_output, &index, 1) == -1) {
        return ErrorAndClose("Error: wrie failed\n", fd_input, fd_output);
      }
    }

    // add last nibble if uneaven
    if (output_ih.width % 2) {
      if (read(fd_input, &read_buffer, sizeof(Color)) != sizeof(Color)) {
        return ErrorAndClose("Error: read failed", fd_input, fd_output);
      }

      char index = reduce(read_buffer, k) << 4;
      if (write(fd_output, &index, 1) == -1) {
        return ErrorAndClose("Error: wrie failed\n", fd_input, fd_output);
      }
    }

    for (uint p = 0; p < padding; p++) {
      if (write(fd_output, &zero, 1) == -1) {
        return ErrorAndClose("Error: wrie failed\n", fd_input, fd_output);
      }
    }
  }

  close(fd_output);
  close(fd_input);
  return EXIT_SUCCESS;
}

int case_16pallete(char *input_file_path, char *output_file_path, uint k) {
  int fd_input = open(input_file_path, O_RDONLY);
  if (fd_input == -1) {
    perror("Error: Could not open file");
    return EXIT_FAILURE;
  }
  FileHeader input_fh;
  InfoHeader input_ih;
  if (read(fd_input, &input_fh, sizeof(input_fh)) != sizeof(input_fh) ||
      read(fd_input, &input_ih, sizeof(input_ih)) != sizeof(input_ih)) {
    fprintf(stderr, "Error: File is too short for a bitmap header\n");
    close(fd_input);
    return EXIT_FAILURE;
  }
  if (input_fh.signature != 0x4D42) {
    fprintf(stderr, "Error: Not a bitmap (signature is not BM)\n");
    close(fd_input);
    return EXIT_FAILURE;
  }
  FileHeader output_fh = input_fh;
  InfoHeader output_ih = input_ih;

  char bits_per_pixel = 8;

  uint pallete_amout = 1u << bits_per_pixel;

  uint pallete_size = sizeof(PalleteColor) * pallete_amout;

  uint32_t output_stride = (output_ih.width * bits_per_pixel + 31) / 32 * 4;

  output_ih.imageSize = output_ih.height * output_stride;
  output_ih.bitsPerPixel = bits_per_pixel;
  output_ih.colorsUsed = pallete_amout;
  output_fh.dataOffset += pallete_size;
  output_fh.fileSize = output_fh.dataOffset + output_ih.imageSize;

  int fd_output = open(output_file_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (fd_output == -1) {
    perror("Error: Could not open file");
    close(fd_output);
    return EXIT_FAILURE;
  }

  write(fd_output, &output_fh, sizeof(FileHeader));
  write(fd_output, &output_ih, sizeof(InfoHeader));

  PalleteColor *pallete = malloc(pallete_size);
  for (int i = 0; i < pallete_amout; i++) {
    uint8_t b = (i >> k * 2) & 0b11;
    uint8_t g = (i >> k) & 0b11;
    uint8_t r = i & 0b11;

    uint8_t B = (b * 0xFF) / 0b11;
    uint8_t G = (g * 0xFF) / 0b11;
    uint8_t R = (r * 0xFF) / 0b11;

    PalleteColor color = (PalleteColor){B, G, R, 0x00};
    pallete[i] = color;
  }
  if (write(fd_output, pallete, pallete_size) != pallete_size) {
    return ErrorAndClose("Error: lseek failed\n", fd_input, fd_output);
  }
  free(pallete);

  int input_stride = (input_ih.width * 3 + 3) / 4 * 4;

  int padding = output_stride - output_ih.width;

  Color read_buffer;
  char zero = 0;

  for (int y = 0; y < output_ih.height; y++) {

    if (lseek(fd_input, input_fh.dataOffset + (input_stride * y), SEEK_SET) ==
        -1) {
      return ErrorAndClose("Error: lseek failed\n", fd_input, fd_output);
    }

    for (int x = 0; x < output_ih.width; x++) {
      if (read(fd_input, &read_buffer, sizeof(Color)) != sizeof(Color)) {
        return ErrorAndClose("Error: read failed", fd_input, fd_output);
      }
      // 00xxxxxx
      uint8_t index = reduce(read_buffer, k);
      if (write(fd_output, &index, 1) == -1) {
        return ErrorAndClose("Error: wrie failed\n", fd_input, fd_output);
      }
    }

    for (uint p = 0; p < padding; p++) {
      if (write(fd_output, &zero, 1) == -1) {
        return ErrorAndClose("Error: wrie failed\n", fd_input, fd_output);
      }
    }
  }

  close(fd_output);
  close(fd_input);
  return EXIT_SUCCESS;
}

int case_nopallete(char *input_file_path, char *output_file_path, uint k) {
  int fd_input = open(input_file_path, O_RDONLY);
  if (fd_input == -1) {
    perror("Error: Could not open file");
    return EXIT_FAILURE;
  }

  FileHeader input_fh;
  InfoHeader input_ih;
  if (read(fd_input, &input_fh, sizeof(input_fh)) != sizeof(input_fh) ||
      read(fd_input, &input_ih, sizeof(input_ih)) != sizeof(input_ih)) {
    fprintf(stderr, "Error: File is too short for a bitmap header\n");
    close(fd_input);
    return EXIT_FAILURE;
  }

  if (input_fh.signature != 0x4D42) {
    fprintf(stderr, "Error: Not a bitmap (signature is not BM)\n");
    close(fd_input);
    return EXIT_FAILURE;
  }

  int stripe = (input_ih.width * sizeof(Color) + 3) / 4 * 4;

  int fd_output = open(output_file_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (fd_output == -1) {
    perror("Error: Could not create file");
    close(fd_input);
    return EXIT_FAILURE;
  }

  write(fd_output, &input_fh, sizeof(FileHeader));
  write(fd_output, &input_ih, sizeof(InfoHeader));

  int padding = stripe - input_ih.width * sizeof(Color);

  char zero = 0;
  Color read_buffer;
  for (int y = 0; y < input_ih.height; y++) {

    if (lseek(fd_input, input_fh.dataOffset + (stripe * y), SEEK_SET) == -1) {
      return ErrorAndClose("Error: lseek failed\n", fd_input, fd_output);
    }

    for (int x = 0; x < input_ih.width; x++) {

      if (read(fd_input, &read_buffer, sizeof(Color)) != sizeof(Color)) {
        return ErrorAndClose("Error: read failed", fd_input, fd_output);
      }
      uint8_t mask = 0xFF << (8 - k);
      //((1u << k) - 1) == 2**k -1

      read_buffer.r = (read_buffer.r & mask);
      read_buffer.g = (read_buffer.g & mask);
      read_buffer.b = (read_buffer.b & mask);

      if (write(fd_output, &read_buffer, sizeof(Color)) == -1) {
        return ErrorAndClose("Error: wrie failed\n", fd_input, fd_output);
      }
    }

    for (int p = 0; p < padding; p++) {
      if (write(fd_output, &zero, 1) == -1) {
        return ErrorAndClose("Error: wrie failed\n", fd_input, fd_output);
      }
    }
  }
  return EXIT_SUCCESS;
};

int reduceImage(char *input_file_path, char *output_file_path, uint k) {
  switch (k) {
  case 1:
    return case_8pallete(input_file_path, output_file_path, k);
  case 2:
    return case_16pallete(input_file_path, output_file_path, k);
  default:
    return case_nopallete(input_file_path, output_file_path, k);
  }
}
