#ifndef __RR_TEMP_H
#define __RR_TEMP_H

#include <stdarg.h>

#define TEMP_CAPACITY (8*1024*1024)

char *temp_strdup(const char *cstr);
char *temp_strndup(const char *cstr, size_t size);
void *temp_alloc(size_t size);
char *temp_sprintf(const char *format, ...) __attribute__ ((format (printf, 1, 2)));
char *temp_vsprintf(const char *format, va_list ap);
void temp_reset(void);
size_t temp_save(void);
void temp_rewind(size_t checkpoint);

#endif // __RR_TEMP_H

#ifdef RR_IMPL

static char _temp_buffer[TEMP_CAPACITY];
static size_t _temp_index = 0;

char *temp_strdup(const char *cstr) {
  size_t len = 0;
  while (cstr[len] != '\0') len++;
  char *cpy = temp_alloc(len+1);
  for (size_t i = 0; i < len; ++i) cpy[i] = cstr[i];
  return cpy;
}

char *temp_strndup(const char *cstr, size_t size) {
  size_t len = strlen(cstr);
  size_t cap = (len < size ? len : size) + 1;
  char *cpy = temp_alloc(cap);
  for (size_t i = 0; i < cap-1; ++i) cpy[i] = cstr[i];
  return cpy;
}

void *temp_alloc(size_t size) {
  if ((TEMP_CAPACITY - _temp_index) < size) {
    fprintf(stderr, "[FATAL] Out of temporary memory (requested %zu bytes, %zu available)\n", size, TEMP_CAPACITY - _temp_index);
    exit(1);
  }
  char *buf = &_temp_buffer[_temp_index];
  _temp_index += size;
  for (size_t i = 0; i < size; ++i) buf[i] = 0;
  return buf;
}

char *temp_sprintf(const char *format, ...) {
  va_list ap;
  va_start(ap, format);
  char *str = temp_vsprintf(format, ap);
  va_end(ap);
  return str;
}

char *temp_vsprintf(const char *format, va_list ap) {
  va_list ap2;
  va_copy(ap2, ap);
  int n = vsnprintf(NULL, 0, format, ap2);
  va_end(ap2);
  if (n < 0) {
    fprintf(stderr, "[FATAL] vsnprintf failed when calculating size\n");
    exit(1);
  }
  char *str = temp_alloc(n + 1);
  n = vsnprintf(str, n+1, format, ap);
  if (n < 0) {
    fprintf(stderr, "[FATAL] vsnprintf failed when writing string\n");
    exit(1);
  }
  return str;
}

void temp_reset(void) {
  _temp_index = 0;
}

size_t temp_save(void) {
  return _temp_index;
}

void temp_rewind(size_t checkpoint) {
  if (checkpoint > TEMP_CAPACITY) checkpoint = TEMP_CAPACITY;
  _temp_index = checkpoint;
}

#endif // RR_IMPL
