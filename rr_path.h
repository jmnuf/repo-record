#ifndef __RR_PATH_H
#define __RR_PATH_H

#include <stdbool.h>

const char *get_pwd_path(void);
const char *get_pwd_name(void);

bool mkdir_if_not_exists(const char *path);

#endif // __RR_PATH_H

#ifdef RR_IMPL
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <libgen.h>
#include <limits.h>
#include <sys/stat.h>

const char *get_pwd_path(void) {
  static char cwd_path[4096] = {0};
  const char *cwd = getcwd(cwd_path, sizeof(cwd_path));
  if (!cwd) {
    char *error = temp_sprintf("[ERROR] Failed to get the current working directory: %s", strerror(errno));
    fputs(error, stderr);
    fputc('\n', stderr);
    fflush(stderr);
    exit(6);
  }
  return cwd_path;
}

const char *get_pwd_name(void) {
  static char cwd_name[4096] = {0};
  const char *cwd_path = get_pwd_path();
  strcpy(cwd_name, cwd_path);
  const char *dir_name = basename(cwd_name);
  return dir_name;
}

bool mkdir_if_not_exists(const char *path) {
  int result = mkdir(path, 0755);
  if (result < 0) {
    if (errno != EEXIST) {
      fprintf(stderr, "[ERROR] Failed to create folder `%s`: %s\n", path, strerror(errno));
      return false;
    }
  }
  return true;
}

#endif // RR_IMPL
