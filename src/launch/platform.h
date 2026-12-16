#ifndef WARRANT_LAUNCH_PLATFORM_H
#define WARRANT_LAUNCH_PLATFORM_H

#include <stddef.h>
#include <stdint.h>

enum {
  S9_PAGE=16384, S9_STACK=4*S9_PAGE, S9_TEXT_MAX=4<<20, S9_DATA_MAX=20<<20,
  S9_NATIVE_OPS=2048, S9_IMAGE_MAX=8<<20, S9_THREAD_MAX=64<<20
};

typedef struct {
  uintptr_t base;
  size_t size;
} Span;

typedef struct {
  Span text, stack;
  void *data;
  size_t size, image;
  unsigned held;
} Reservation;

int separated(const Span *s, size_t n);
int reserve_pages(Reservation *r, size_t size, uintptr_t anchor, uintptr_t entry);
void release_pages(Reservation *r);

#endif
