/* One-shot reservation for the pinned Darwin arm64 command. The main
   thread calls the leaf interpreter while the main image stays mapped. */
#define _DARWIN_C_SOURCE
#include <mach-o/loader.h>
#include <pthread.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include "launch/platform.h"

/* Darwin libSystem ABI. The main image starts with its Mach header.
   Use the slid header for the address and the segment's virtual size. */
extern const struct mach_header_64 *_dyld_get_image_header(uint32_t);
extern unsigned char *getsegmentdata(const struct mach_header_64 *,const char *,unsigned long *);

static int segments_ok(const struct mach_header_64 *header, unsigned long text_length) {
  static const char *const allowed[]={
    "__PAGEZERO","__TEXT","__DATA_CONST","__DATA","__LINKEDIT"
  };
  if (header->magic!=MH_MAGIC_64 || header->filetype!=MH_EXECUTE ||
      sizeof *header>text_length || header->sizeofcmds>text_length-sizeof *header)
    return 0;
  const unsigned char *p=(const unsigned char *)header+sizeof *header;
  size_t left=header->sizeofcmds;
  unsigned seen=0;
  for (uint32_t i=0;i<header->ncmds;i++) {
    struct load_command lc;
    if (left<sizeof lc) return 0;
    memcpy(&lc,p,sizeof lc);
    if (lc.cmdsize<sizeof lc || lc.cmdsize>left || lc.cmdsize%8) return 0;
    if (lc.cmd==LC_SEGMENT_64) {
      struct segment_command_64 seg;
      if (lc.cmdsize<sizeof seg) return 0;
      memcpy(&seg,p,sizeof seg);
      unsigned k=0;
      while (k<5 && strncmp(seg.segname,allowed[k],sizeof seg.segname)) k++;
      if (k==5 || (seen&(1u<<k))) return 0;
      if (!k && seg.filesize) return 0;
      seen|=1u<<k;
    }
    p+=lc.cmdsize;
    left-=lc.cmdsize;
  }
  return !left && seen==0x1fu;
}

static int stack_window(uintptr_t top, size_t total, uintptr_t anchor, Span *out) {
  if (top%S9_PAGE || top<total || total<S9_STACK || total>S9_THREAD_MAX ||
      anchor>=top || anchor<top-total) return 0;
  uintptr_t page=anchor-anchor%S9_PAGE;
  uintptr_t high=top-page>2*S9_PAGE ? page+2*S9_PAGE : top;
  if (high<S9_STACK || high-S9_STACK<top-total || anchor<high-S9_STACK+2*S9_PAGE) return 0;
  *out=(Span){high-S9_STACK,S9_STACK};
  return 1;
}

int separated(const Span *s, size_t n) {
  for (size_t i=0;i<n;i++) {
    if (!s[i].base || !s[i].size || s[i].size>UINTPTR_MAX-s[i].base) return 0;
    for (size_t j=0;j<i;j++)
      if (s[j].base<s[i].base+s[i].size && s[i].base<s[j].base+s[j].size) return 0;
  }
  return 1;
}

void release_pages(Reservation *r) {
  if (r->held>=2) (void)munlock(r->data,r->size);
  if (r->held>=1) (void)munlock((void *)r->stack.base,r->stack.size);
  (void)munmap(r->data,r->size);
  r->held=0;
}

int reserve_pages(Reservation *r, size_t size, uintptr_t anchor, uintptr_t entry) {
  if (getpagesize()!=S9_PAGE || !pthread_main_np() || !size ||
      size>S9_DATA_MAX || size%S9_PAGE) return 0;
  const struct mach_header_64 *header=_dyld_get_image_header(0);
  unsigned long length=0;
  if (!header || getsegmentdata(header,"__TEXT",&length)!=(const unsigned char *)header ||
      !length || length>S9_TEXT_MAX || (uintptr_t)header%S9_PAGE ||
      !segments_ok(header,length)) return 0;
  if (entry<(uintptr_t)header || entry-(uintptr_t)header>=length) return 0;
  r->text=(Span){(uintptr_t)header,((length+S9_PAGE-1)/S9_PAGE)*S9_PAGE};
  r->image=r->text.size;
  const char *segments[]={"__DATA_CONST","__DATA","__LINKEDIT"};
  for (size_t j=0;j<sizeof segments/sizeof *segments;j++) {
    unsigned long bytes=0;
    if (!getsegmentdata(header,segments[j],&bytes) || !bytes ||
        bytes>S9_IMAGE_MAX-r->image) return 0;
    r->image+=(bytes+S9_PAGE-1)/S9_PAGE*S9_PAGE;
  }

  /* One page containing the caller's anchor, one above and two below.
     Clamp the top at the thread's actual stack end. */
  uintptr_t top=(uintptr_t)pthread_get_stackaddr_np(pthread_self());
  size_t total=pthread_get_stacksize_np(pthread_self());
  if (!stack_window(top,total,anchor,&r->stack)) return 0;
  r->held=0;
  r->size=size;
  r->data=mmap(NULL,size,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);
  if (r->data==MAP_FAILED) return 0;
  Span spans[]={r->text,r->stack,{(uintptr_t)r->data,size}};
  if (!separated(spans,3) || (uintptr_t)r->data%S9_PAGE) goto fail;
  /* Commit private writable pages now, including the last page. */
  for (size_t i=0;i<size;i+=S9_PAGE) ((volatile unsigned char *)r->data)[i]=0;
  /* Immutable code is reserved by dyld for the life of the process.
     Fault in its text. Darwin can refuse mlock on an RX mapping. */
  for (size_t i=0;i<length;i+=S9_PAGE) (void)((const volatile unsigned char *)header)[i];
  if (mlock((void *)r->stack.base,r->stack.size)) goto fail;
  r->held=1;
  if (mlock(r->data,size)) goto fail;
  r->held=2;
  return 1;
fail:
  release_pages(r);
  return 0;
}
