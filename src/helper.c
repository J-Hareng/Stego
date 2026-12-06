#include "funcs.h"
#include <stdlib.h>
#include <unistd.h>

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

int Open_bmp_file(BmpFile *bmp_file, char *path) {

  int fd = open(path, O_RDONLY);
  if (fd == -1) {
    perror("Error: Could not open file");
    return EXIT_FAILURE;
  }

  FileHeader fh;
  InfoHeader ih;
  if (get_headers(fd, &fh, &ih) != EXIT_SUCCESS) {
    close(fd);
    return EXIT_FAILURE;
  }

  bmp_file->fh = fh;
  bmp_file->ih = ih;
  bmp_file->fd = fd;

  return EXIT_SUCCESS;
}

int Copy_and_create_file(BmpFile *destination_bmp, BmpFile *source_bmp,
                         char *path) {
  int fd;
  if (create_file(&fd, path) != EXIT_SUCCESS) {
    close(source_bmp->fd);
    return EXIT_FAILURE;
  };

  destination_bmp->fd = fd;
  destination_bmp->fh = source_bmp->fh;
  destination_bmp->ih = source_bmp->ih;

  return EXIT_SUCCESS;
}

int WriteHeader(BmpFile *bmp_file) {

  lseek(bmp_file->fd, 0, SEEK_SET);

  if (write(bmp_file->fd, &bmp_file->fh, sizeof(FileHeader)) !=
      sizeof(FileHeader)) {
    close(bmp_file->fd);
    return EXIT_FAILURE;
  }
  if (write(bmp_file->fd, &bmp_file->ih, sizeof(FileHeader)) !=
      sizeof(FileHeader)) {
    close(bmp_file->fd);
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
