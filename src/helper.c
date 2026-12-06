#include "funcs.h"
#include <stdlib.h>

int get_headers(int fd, FileHeader *fh, InfoHeader *ih) {

  if (read(fd, fh, sizeof(FileHeader)) != sizeof(FileHeader) ||
      read(fd, ih, sizeof(InfoHeader)) != sizeof(InfoHeader)) {
    fprintf(stderr, "Error: File is too short for a bitmap header\n");
    close(fd);
    return EXIT_FAILURE;
  }

  if (fh->signature != 0x4D42) {
    fprintf(stderr, "Error: Not a bitmap (signature is not BM)\n");
    close(fd);
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}

int create_file(int *fd, char *path) {
  *fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (*fd == -1) {
    perror("Error: Could not open file ");
    close(*fd);
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
