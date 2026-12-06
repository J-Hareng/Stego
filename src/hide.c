#include "funcs.h"
#include <stdlib.h>
#include <unistd.h>

char *rescaled_secret_name = "secret_rescaled.bmp";

int hideImage(char *input_file_cover_path, char *input_file_secret_path,
              char *output_file_path, uint k) {

  BmpFile cover_file;
  BmpFile secret_file;
  if (Open_bmp_file(&cover_file, input_file_cover_path) != EXIT_SUCCESS) {
    return EXIT_FAILURE;
  }

  if (Open_bmp_file(&cover_file, input_file_cover_path) != EXIT_SUCCESS) {
    close(cover_file.fd);
    return EXIT_FAILURE;
  }

  if (secret_file.ih.width != cover_file.ih.width ||
      secret_file.ih.height != cover_file.ih.height) {
    close(secret_file.fd);
    // Resize if needed
    if (resizeImage(input_file_secret_path, rescaled_secret_name,
                    cover_file.ih.width, cover_file.ih.width) != EXIT_SUCCESS) {
      close(cover_file.fd);
      return EXIT_FAILURE;
    }

    // Open file up again
    if (Open_bmp_file(&cover_file, rescaled_secret_name) != EXIT_SUCCESS) {
      close(cover_file.fd);
      return EXIT_FAILURE;
    }
  }

  // Copy headers form cover
  BmpFile output_file;
  if (Copy_and_create_file(&output_file, &cover_file, output_file_path) !=
      EXIT_FAILURE) {

    close(secret_file.fd);
    return EXIT_FAILURE;
  }

  if (WriteHeader(&output_file) != EXIT_SUCCESS) {
    close(secret_file.fd);
    close(cover_file.fd);
  }

  // possition both files
  if (lseek(secret_file.fd, secret_file.fh.dataOffset, SEEK_SET) !=
          secret_file.fh.dataOffset ||
      lseek(cover_file.fd, cover_file.fh.dataOffset, SEEK_SET) !=
          secret_file.fh.dataOffset) {

    perror("lseek failed to possition files");
    close(secret_file.fd);
    close(cover_file.fd);
    close(output_file.fd);
  }

  char zero = 0;

  Color read_buffer_cover;
  Color read_buffer_secret;

  Color new_color_buffer;

  int stripe = (output_file.ih.width * sizeof(Color) + 3) / 4 * 4;
  int padding = stripe - output_file.ih.width * sizeof(Color);

  for (int i = 0; i < output_file.ih.height; i++) {

    int ptr = secret_file.fh.dataOffset + i * stripe;

    // move pointer to next row;
    if (lseek(secret_file.fd, ptr, SEEK_SET) == -1 ||
        lseek(cover_file.fd, ptr, SEEK_SET) != -1) {

      perror("lseek failed to possition files");
      close(secret_file.fd);
      close(cover_file.fd);
      close(output_file.fd);
    }

    for (int j = 0; j < output_file.ih.width; j++) {
      // read colors
      if (read(cover_file.fd, &read_buffer_cover, sizeof(Color)) !=
              sizeof(Color) ||
          read(secret_file.fd, &read_buffer_secret, sizeof(Color)) !=
              sizeof(Color)) {
        close(secret_file.fd);
        close(cover_file.fd);
        close(output_file.fd);
      }

      uint8_t mask = 0xFF << (8 - k);
      uint8_t R = (read_buffer_secret.r & mask);
      uint8_t G = (read_buffer_secret.g & mask);
      uint8_t B = (read_buffer_cover.b & mask);

      new_color_buffer.r = R | read_buffer_secret.r >> (8 - k);
      new_color_buffer.g = G | read_buffer_secret.g >> (8 - k);
      new_color_buffer.b = B | read_buffer_secret.b >> (8 - k);

      if (write(output_file.fd, &new_color_buffer, sizeof(new_color_buffer)) !=
          sizeof(new_color_buffer)) {

        perror("writing color failed");
        close(secret_file.fd);
        close(cover_file.fd);
        close(output_file.fd);
      }
    }

    for (int p = 0; p < padding; p++) {

      if (write(output_file.fd, &zero, 1) == -1) {
        perror("padding failed");
        close(secret_file.fd);
        close(cover_file.fd);
        close(output_file.fd);
      }
    }
  }

  return EXIT_SUCCESS;
}
