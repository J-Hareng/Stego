#include "funcs.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int ErrorAndClose(char *message, int file1, int file2) {
  perror(message);
  close(file1);
  close(file2);
  return EXIT_FAILURE;
}

int resizeImage(char *input_file, char *output_file, uint new_width,
                uint new_height) {

  int fd_input = open(input_file, O_RDONLY);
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

  int input_stripe = (input_ih.width * 3 + 3) / 4 * 4;
  int output_stripe = (new_width * 3 + 3) / 4 * 4;

  // setup new file header
  int fd_output = open(output_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (fd_input == -1) {
    perror("Error: Could not open file");
    close(fd_input);
    return EXIT_FAILURE;
  }
  uint32_t new_body_size = output_stripe * new_height;

  FileHeader output_fh = input_fh;
  InfoHeader output_ih = input_ih;

  output_fh.fileSize = input_fh.dataOffset + new_body_size;
  output_ih.imageSize = new_body_size;

  output_ih.width = new_width;
  output_ih.height = new_height;

  write(fd_output, &output_fh, sizeof(FileHeader));
  write(fd_output, &output_ih, sizeof(InfoHeader));

  // copy color
  if (lseek(fd_input, input_fh.dataOffset, SEEK_SET) == -1 ||
      lseek(fd_output, output_fh.dataOffset, SEEK_SET) == -1) {
    return ErrorAndClose("Error: lseek failed\n", fd_input, fd_output);
  }

  Color read_buffer;

  int padding = output_stripe - new_width * sizeof(Color);
  uint8_t zero = 0;

  for (int zy = 0; zy < new_height; zy++) {

    // qy = zy * quellHoehe / zielHoehe
    int qy = zy * input_ih.height / new_height;

    for (int zx = 0; zx < new_width; zx++) {
      // qx = zx * quellBreite / zielBreite
      int qx = zx * input_ih.width / new_width;
      int ziel_index = (zy * new_width) + zx;
      int quell_index = (qy * input_stripe) + qx * sizeof(Color);

      if (lseek(fd_input, input_fh.dataOffset + (quell_index), SEEK_SET) ==
          -1) {
        return ErrorAndClose("Error: lseek failed\n", fd_input, fd_output);
      }
      if (read(fd_input, &read_buffer, sizeof(Color)) != sizeof(Color)) {
        return ErrorAndClose("Error: read failed", fd_input, fd_output);
      }

      if (write(fd_output, &read_buffer, sizeof(Color)) == -1) {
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
