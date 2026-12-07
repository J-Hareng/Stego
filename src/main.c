#include "funcs.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>

int main(int argc, char *argv[]) {
  if (argc <= 2) {
    fprintf(stderr, "Usage: %s <command> <file.bmp>\n", argv[0]);
    return EXIT_FAILURE;
  }
  char *arg = argv[1];

  if (strcmp(arg, "info") == 0) {
    char *path = argv[2];
    if (path == NULL || checkfile(path) == EXIT_FAILURE) {
      fprintf(stderr, "Error: %s is not a valid file.\n", path);
      return EXIT_FAILURE;
    }
    printf("File info:\n");
    return readInfoHeader(path);

  } else if (strcmp(arg, "resize") == 0) {
    if (argc != 6) {
      fprintf(stderr,
              "Usage: %s resize <input_file.bmp> <output_file.bmp> <new_width> "
              "<new_height> \n",
              argv[0]);
      return EXIT_FAILURE;
    }

    char *input_file_path = argv[2];
    char *output_file_path = argv[3];
    uint new_width = atoi(argv[4]);
    uint new_height = atoi(argv[5]);

    if (new_width <= 0 || new_height <= 0) {
      fprintf(stderr, "Width and height must be positive integers.\n");
      return EXIT_FAILURE;
    }

    return resizeImage(input_file_path, output_file_path, new_width,
                       new_height);
  } else if (strcmp(arg, "reduce") == 0) {

    if (!(argc == 4 || argc == 6)) {
      fprintf(stderr,
              "Usage: %s reduce <input_file.bmp> <output_file.bmp> [-bits] \n",
              argv[0]);
      return EXIT_FAILURE;
    }

    char *input_file_path = argv[2];
    char *output_file_path = argv[3];
    u_int8_t k = 1;

    if (argc == 6 && strcmp(argv[4], "-bits") == 0) {
      k = atoi(argv[5]);
    }

    return reduceImage(input_file_path, output_file_path, k);
  } else if (strcmp(arg, "hide") == 0) {

    if (!(argc == 5 || argc == 7)) {
      fprintf(stderr,
              "Usage: %s hide <cover.bmp> <secret.bmp> <output_file.bmp> "
              "[-bits] \n",
              argv[0]);
      return EXIT_FAILURE;
    }

    char *cover_file_path = argv[2];
    char *secret_file_path = argv[3];
    char *output_file_path = argv[4];
    u_int8_t k = 1;

    if (argc == 7 && strcmp(argv[5], "-bits") == 0) {
      printf("%d", atoi(argv[6]));
      k = atoi(argv[6]);
    }

    return hideImage(cover_file_path, secret_file_path, output_file_path, k);
  } else if (strcmp(arg, "reveal") == 0) {

    if (!(argc == 4 || argc == 6)) {
      fprintf(stderr,
              "Usage: %s hide <cover.bmp> <secret.bmp> <output_file.bmp> "
              "[-bits] \n",
              argv[0]);
      return EXIT_FAILURE;
    }

    char *input_file_path = argv[2];
    char *output_file_path = argv[3];
    u_int8_t k = 1;

    if (argc == 6 && strcmp(argv[4], "-bits") == 0) {
      k = atoi(argv[5]);
    }

    return reveal(input_file_path, output_file_path);
  };
  printf("Invalid argument\n");
  return EXIT_SUCCESS;
}

int checkfile(char *filename) {
  int fd = open(filename, O_RDONLY);
  if (fd == -1) {
    perror("Error: Could not open file");
    return EXIT_FAILURE;
  }

  close(fd);
  return EXIT_SUCCESS;
}
