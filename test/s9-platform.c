/* Test the actual reservation on this platform. Also exercise each
   partial failure without exhausting a shared host resource. */
#define _DARWIN_C_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#define REQUIRE(x) do { if (!(x)) { perror(#x); exit(1); } } while (0)

static unsigned deny,locks,unlocks,unmaps;
static int acquire(const void *p, size_t n) {
  if (++locks==deny) {
    errno=ENOMEM;
    return -1;
  }
  int status=mlock(p,n);
  if (status) fprintf(stderr,"lock=%u bytes=%lu errno=%d\n",locks,(unsigned long)n,errno);
  return status;
}
static int release(const void *p, size_t n) {
  ++unlocks;
  return munlock(p,n);
}
static int unmap(void *p, size_t n) {
  ++unmaps;
  return munmap(p,n);
}
#define mlock acquire
#define munlock release
#define munmap unmap
#include "../src/launch/platform.c"

static void reserve_test(void) {
  volatile unsigned char anchor=0;
  Reservation r;
  uintptr_t top=(uintptr_t)pthread_get_stackaddr_np(pthread_self());
  size_t extent=pthread_get_stacksize_np(pthread_self());
  REQUIRE(extent>=S9_STACK && extent<=(64u<<20));
  REQUIRE(!reserve_pages(&r,0,(uintptr_t)&anchor,(uintptr_t)reserve_test));
  REQUIRE(!reserve_pages(&r,S9_PAGE-1,(uintptr_t)&anchor,(uintptr_t)reserve_test));
  REQUIRE(!reserve_pages(&r,S9_DATA_MAX+S9_PAGE,(uintptr_t)&anchor,(uintptr_t)reserve_test));
  REQUIRE(!reserve_pages(&r,S9_PAGE,UINTPTR_MAX,(uintptr_t)reserve_test));
  REQUIRE(!reserve_pages(&r,S9_PAGE,(uintptr_t)&anchor,1));
  REQUIRE(locks==0 && unmaps==0);
  for (deny=1;deny<=2;deny++) {
    locks=unlocks=unmaps=0;
    REQUIRE(!reserve_pages(&r,S9_PAGE,(uintptr_t)&anchor,(uintptr_t)reserve_test));
    if (locks!=deny || unlocks!=deny-1 || unmaps!=1)
      fprintf(stderr,"deny=%u locks=%u unlocks=%u unmaps=%u\n",deny,locks,unlocks,unmaps);
    REQUIRE(locks==deny && unlocks==deny-1 && unmaps==1);
  }
  locks=unlocks=unmaps=deny=0;
  REQUIRE(reserve_pages(&r,S9_PAGE,(uintptr_t)&anchor,(uintptr_t)reserve_test));
  REQUIRE(locks==2 && !unlocks && !unmaps);
  REQUIRE(r.image>=r.text.size && r.image<=S9_IMAGE_MAX);
  REQUIRE(r.stack.size==65536 && r.stack.base>=top-extent &&
          r.stack.base+r.stack.size<=top && (uintptr_t)&anchor>=r.stack.base+2*S9_PAGE &&
          (uintptr_t)&anchor<r.stack.base+r.stack.size);
  unsigned char *p=r.data;
  REQUIRE(!p[0] && !p[S9_PAGE-1]);
  p[0]=p[S9_PAGE-1]=1;
  printf("page=%u image=%lu text=%lu thread=%lu native_stack=%lu\n",S9_PAGE,
         (unsigned long)r.image,(unsigned long)r.text.size,(unsigned long)extent,
         (unsigned long)r.stack.size);
  release_pages(&r);
  REQUIRE(unlocks==2 && unmaps==1);
}

static void window_and_segments_test(void) {
  Span w={0};
  uintptr_t top=16*S9_PAGE;
  /* Exact minimum thread stack (total == S9_STACK) must be reachable. */
  REQUIRE(stack_window(top,S9_STACK,top-16,&w));
  REQUIRE(w.base==top-S9_STACK && w.size==S9_STACK);
  REQUIRE(stack_window(top,S9_STACK,top-2*S9_PAGE,&w));
  REQUIRE(w.base==top-S9_STACK && w.size==S9_STACK);
  /* Less than two full pages below anchor must be refused. */
  REQUIRE(!stack_window(top,S9_STACK,top-2*S9_PAGE-1,&w));
  REQUIRE(!stack_window(top,S9_STACK-S9_PAGE,top-16,&w));
  /* Five-page stack with anchor two pages below top clamps cleanly. */
  REQUIRE(stack_window(top,5*S9_PAGE,top-2*S9_PAGE-1,&w));
  REQUIRE(w.base==top-5*S9_PAGE && w.size==S9_STACK);
  REQUIRE(!stack_window(top,5*S9_PAGE,top-3*S9_PAGE-1,&w));

  /* Synthetic Mach-O header checks: exact 5 segments pass, extra or
     nonzero __PAGEZERO or duplicate segment fails. */
  struct {
    struct mach_header_64 h;
    struct segment_command_64 s[6];
  } fake;
  static const char *const names[5]={
    "__PAGEZERO","__TEXT","__DATA_CONST","__DATA","__LINKEDIT"
  };
  memset(&fake,0,sizeof fake);
  fake.h.magic=MH_MAGIC_64;
  fake.h.filetype=MH_EXECUTE;
  fake.h.ncmds=5;
  fake.h.sizeofcmds=5*sizeof(struct segment_command_64);
  for (unsigned i=0;i<5;i++) {
    fake.s[i].cmd=LC_SEGMENT_64;
    fake.s[i].cmdsize=sizeof(struct segment_command_64);
    memcpy(fake.s[i].segname,names[i],strlen(names[i]));
  }
  REQUIRE(segments_ok(&fake.h,S9_PAGE));
  fake.s[0].filesize=1;
  REQUIRE(!segments_ok(&fake.h,S9_PAGE));
  fake.s[0].filesize=0;
  fake.h.ncmds=6;
  fake.h.sizeofcmds=6*sizeof(struct segment_command_64);
  fake.s[5].cmd=LC_SEGMENT_64;
  fake.s[5].cmdsize=sizeof(struct segment_command_64);
  memcpy(fake.s[5].segname,"__EXTRA",7);
  REQUIRE(!segments_ok(&fake.h,S9_PAGE));
  memcpy(fake.s[5].segname,"__DATA\0",7);
  REQUIRE(!segments_ok(&fake.h,S9_PAGE));
}

int main(void) {
  Span s[]={{8,8},{16,24},{40,8}};
  REQUIRE(separated(s,3));
  s[2].base=39;
  REQUIRE(!separated(s,3));
  s[2].base=8;
  REQUIRE(!separated(s,3));
  s[2].base=0;
  REQUIRE(!separated(s,3));
  s[2].base=UINTPTR_MAX-7;
  REQUIRE(!separated(s,3));
  s[2].base=UINTPTR_MAX-8;
  REQUIRE(separated(s,3));
  s[0].size=0;
  REQUIRE(!separated(s,3));
  window_and_segments_test();
  reserve_test();
  return 0;
}
