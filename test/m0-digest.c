/* Host digest ABI controls, also compared to shasum in check-pins. */
#include <assert.h>
#include <string.h>
#include "kernel/digest.h"

int main(void) {
  char h[65];
  assert(digest("",0,h));
  assert(!strcmp(h,"e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
  assert(digest("abc",3,h));
  assert(!strcmp(h,"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
  assert(!digest("abc",(size_t)UINT32_MAX+1,h));
  return 0;
}
