/* Audit the actual TinyCC-linked Mach-O binary and AArch64 execution
   interval directly from raw 32-bit instruction words. No external
   disassembler formatting assumptions are trusted. A compiler or ABI
   change requires a new review, even when source tests still pass. */
#define _DARWIN_C_SOURCE
#include <mach-o/loader.h>
#include <mach-o/nlist.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "launch/platform.h"

static uint64_t fail_pc;
static uint32_t fail_word;
#define REQUIRE(x) do { if (!(x)) { \
  fprintf(stderr,"native audit line %d failed at 0x%llx (0x%08x)\n", \
          __LINE__,(unsigned long long)fail_pc,fail_word); exit(1); \
} } while (0)

static int64_t sext(uint32_t v, unsigned bits) {
  uint32_t sign=1u<<(bits-1);
  return (int64_t)(v&((1u<<bits)-1))-(v&sign ? (int64_t)(1u<<bits) : 0);
}

static int decode_branch(uint32_t w, uint64_t pc, uint64_t *target, int *is_call) {
  *is_call=0;
  if ((w&0xfc000000u)==0x14000000u) { /* B imm26 */
    *target=pc+(uint64_t)(sext(w,26)*4);
    return 1;
  }
  if ((w&0xfc000000u)==0x94000000u) { /* BL imm26 */
    *target=pc+(uint64_t)(sext(w,26)*4);
    *is_call=1;
    return 1;
  }
  if ((w&0xff000010u)==0x54000000u) { /* B.cond imm19 */
    *target=pc+(uint64_t)(sext(w>>5,19)*4);
    return 1;
  }
  if ((w&0x7e000000u)==0x34000000u) { /* CBZ / CBNZ imm19 */
    *target=pc+(uint64_t)(sext(w>>5,19)*4);
    return 1;
  }
  if ((w&0x7e000000u)==0x36000000u) { /* TBZ / TBNZ imm14 */
    *target=pc+(uint64_t)(sext(w>>5,14)*4);
    return 1;
  }
  return 0;
}

static int is_stp_prologue(uint32_t w, unsigned *delta) {
  /* STP x29, x30, [sp, #-imm]! (64-bit pre-index, negative imm7) */
  if ((w&0xffc07fffu)!=0xa9807bfdu) return 0;
  int64_t off=sext(w>>15,7)*8;
  if (off>=0 || -off>4096) return 0;
  *delta=(unsigned)(-off);
  return 1;
}

static int is_ldp_epilogue(uint32_t w, unsigned *delta) {
  /* LDP x29, x30, [sp], #+imm (64-bit post-index, positive imm7) */
  if ((w&0xffc07fffu)!=0xa8c07bfdu) return 0;
  int64_t off=sext(w>>15,7)*8;
  if (off<=0 || off>4096) return 0;
  *delta=(unsigned)off;
  return 1;
}

static int is_sp_addsub_imm(uint32_t w, int *is_sub, unsigned *delta) {
  /* 64-bit ADD/SUB (immediate), S=0, Rd=SP, Rn=SP */
  if ((w&0xbf0003ffu)!=0x910003ffu) return 0;
  unsigned sh=(w>>22)&3u;
  if (sh>1u) return 0;
  uint32_t imm=(w>>10)&0xfffu;
  *is_sub=(w>>30)&1u;
  *delta=sh ? imm<<12 : imm;
  return 1;
}

static int writes_sp(uint32_t w) {
  unsigned rd=w&31u, rn=(w>>5)&31u;
  /* ADD/SUB (immediate), S=0, Rd=SP */
  if ((w&0x3f000000u)==0x11000000u && rd==31u) return 1;
  /* ADD/SUB (extended register), S=0, Rd=SP */
  if ((w&0x3fe00000u)==0x0b200000u && rd==31u) return 1;
  /* Logical (immediate) AND/ORR/EOR (opc != 3 so S=0), Rd=SP */
  if ((w&0x1f800000u)==0x12000000u && ((w>>29)&3u)!=3u && rd==31u) return 1;
  /* Load/Store Pair with writeback (post-index 001 or pre-index 011), Rn=SP */
  if ((w&0x3a000000u)==0x28000000u && ((w>>23)&1u) && rn==31u) return 1;
  /* Load/Store Register (immediate post/pre-index writeback), Rn=SP */
  if ((w&0x3b200400u)==0x38000400u && rn==31u) return 1;
  return 0;
}

static int is_forbidden_control(uint32_t w) {
  /* Any register branch (BR/BLR/RET/ERET/DRPS/PAC branches) except exact bare RET */
  if ((w&0xfe000000u)==0xd6000000u) return w!=0xd65f03c0u;
  /* Exception generation (SVC/HVC/SMC/BRK/HLT/DCPS) */
  if ((w&0xff000000u)==0xd4000000u) return 1;
  /* System instructions other than NOP */
  if ((w&0xff000000u)==0xd5000000u) return w!=0xd503201fu;
  return 0;
}

static int permitted_leaf_noncontrol(uint32_t w) {
  if (w==0xd503201fu) return 1; /* NOP */
  /* Data processing - immediate (ADD/SUB/ADDS/SUBS, logical, MOVZ/MOVN/MOVK, bitfield) */
  if ((w&0x1f000000u)==0x11000000u) return 1; /* ADD/SUB(S) imm */
  if ((w&0x1f800000u)==0x12000000u) return 1; /* logical imm */
  if ((w&0x1f800000u)==0x12800000u) return 1; /* move wide imm */
  if ((w&0x1f800000u)==0x13000000u) return 1; /* bitfield (LSL/LSR/SXTW/UBFX/SBFX) */
  /* Data processing - register (logical, ADD/SUB(S) shifted/ext, CSINC/CSET, UDIV/SDIV/LSLV/LSRV, MADD/MUL) */
  if ((w&0x1f000000u)==0x0a000000u) return 1; /* logical shifted reg (AND/ORR/EOR/MVN/MOV) */
  if ((w&0x1f000000u)==0x0b000000u) return 1; /* ADD/SUB(S) shifted/ext reg */
  if ((w&0x1fe00000u)==0x1a800000u) return 1; /* conditional select (CSET/CSINC/CSEL) */
  if ((w&0x5fe00000u)==0x1ac00000u) return 1; /* 2-source (UDIV/SDIV/LSLV/LSRV/ASRV) */
  if ((w&0x1f000000u)==0x1b000000u) return 1; /* 3-source (MADD/MUL/MSUB) */
  /* Loads and stores (pair no-writeback, unsigned offset, unscaled, register offset) */
  if ((w&0x3a000000u)==0x28000000u && !((w>>23)&1u)) return 1; /* LDP/STP signed offset */
  if ((w&0x3b000000u)==0x39000000u) return 1; /* LDR/STR unsigned offset (incl. B/H/W/X) */
  if ((w&0x3b200c00u)==0x38000000u) return 1; /* LDUR/STUR unscaled */
  if ((w&0x3b200c00u)==0x38200800u) return 1; /* LDR/STR register offset */
  return 0;
}

static int audit_leaf(const uint32_t *code, size_t n, uint64_t start,
                      unsigned *out_count, unsigned *out_back, unsigned *out_stack,
                      FILE *report) {
  unsigned count=0,returns=0,pad=0,back=0,stack=0,stp_size=0;
  int in_prologue=1;
  uint64_t last_grow=0,furthest=0;
  for (size_t i=0;i<n;i++) {
    uint32_t w=code[i];
    uint64_t pc=start+4*(uint64_t)i;
    fail_pc=pc;
    fail_word=w;
    if (returns) {
      if (++pad>3 || w!=0x00000000u) return 0;
      continue;
    }
    if (++count>S9_NATIVE_OPS) return 0;
    if (is_forbidden_control(w)) return 0;
    if (w==0xd65f03c0u) { /* bare RET x30 */
      unsigned ldp_size=0;
      if (i<2 || code[i-2]!=0x910003bfu || !is_ldp_epilogue(code[i-1],&ldp_size) ||
          ldp_size!=stp_size) return 0;
      returns++;
      continue;
    }
    uint64_t to=0;
    int is_call=0;
    if (decode_branch(w,pc,&to,&is_call)) {
      if (is_call || to<start || (to%4)) return 0;
      in_prologue=0;
      if (to>furthest) furthest=to;
      if (to<=pc) {
        if (!last_grow || to<=last_grow || to<start+16) return 0;
        if (report) fprintf(report,"engine branch %u -> %llu\n",
                            count-1,(unsigned long long)((to-start)/4));
        back++;
      }
      continue;
    }
    unsigned delta=0;
    int is_sub=0;
    if (is_stp_prologue(w,&delta)) {
      if (!in_prologue || i>=8 || stp_size || stack+delta>4096) return 0;
      stp_size=delta;
      stack+=delta;
      last_grow=pc;
      continue;
    }
    if (is_sp_addsub_imm(w,&is_sub,&delta)) {
      if (!is_sub || !in_prologue || i>=8 || !delta || delta>4096 || stack+delta>4096) return 0;
      stack+=delta;
      last_grow=pc;
      continue;
    }
    if (w==0x910003bfu) { /* MOV sp, x29: epilogue only */
      if (i+2>=n || code[i+2]!=0xd65f03c0u) return 0;
      continue;
    }
    if (is_ldp_epilogue(w,&delta)) {
      if (i+1>=n || code[i+1]!=0xd65f03c0u || delta!=stp_size) return 0;
      continue;
    }
    if (writes_sp(w)) return 0;
    if (!permitted_leaf_noncontrol(w)) return 0;
  }
  if (returns!=1 || !stack || furthest>=start+4*(uint64_t)count) return 0;
  *out_count=count;
  *out_back=back;
  *out_stack=stack;
  return 1;
}

static int audit_caller(const uint32_t *code, size_t n, uint64_t start,
                        uint64_t leaf_addr, uint64_t leaf_end, unsigned *out_stack) {
  unsigned returns=0,pad=0,stack=0,stp_size=0,entries=0;
  int in_prologue=1;
  uint64_t entry_pc=0,last_grow=0,end_pc=start+4*(uint64_t)n;
  for (size_t i=0;i<n;i++) {
    uint32_t w=code[i];
    uint64_t pc=start+4*(uint64_t)i;
    fail_pc=pc;
    fail_word=w;
    if (returns) {
      if (++pad>3 || w!=0x00000000u) return 0;
      continue;
    }
    if (is_forbidden_control(w)) return 0;
    if (w==0xd65f03c0u) {
      unsigned ldp_size=0;
      if (i<2 || code[i-2]!=0x910003bfu || !is_ldp_epilogue(code[i-1],&ldp_size) ||
          ldp_size!=stp_size) return 0;
      returns++;
      continue;
    }
    uint64_t to=0;
    int is_call=0;
    if (decode_branch(w,pc,&to,&is_call)) {
      in_prologue=0;
      if (is_call) {
        if (to>=leaf_addr && to<leaf_end) {
          if (to!=leaf_addr || entries) return 0;
          entries++;
          entry_pc=pc;
        }
        continue;
      }
      /* Non-call branch must stay within caller and never enter leaf or loop across BL _interpret. */
      if (to>=leaf_addr && to<leaf_end) return 0;
      if (to<start || to>=end_pc || (to%4)) return 0;
      if (to<=pc) {
        if (!entries || to<=entry_pc || to<=last_grow) return 0;
      }
      continue;
    }
    unsigned delta=0;
    int is_sub=0;
    if (is_stp_prologue(w,&delta)) {
      if (!in_prologue || i>=8 || stp_size || stack+delta>4096) return 0;
      stp_size=delta;
      stack+=delta;
      last_grow=pc;
      continue;
    }
    if (is_sp_addsub_imm(w,&is_sub,&delta)) {
      if (!entries) {
        if (!is_sub || !in_prologue || i>=8 || !delta || delta>4096 || stack+delta>4096) return 0;
        stack+=delta;
        last_grow=pc;
      } else {
        /* Post-call variadic printf/fprintf arg slot adjustment outside the execution interval. */
        if (!delta || delta>4096) return 0;
      }
      continue;
    }
    if (w==0x910003bfu) {
      if (i+2>=n || code[i+2]!=0xd65f03c0u) return 0;
      continue;
    }
    if (is_ldp_epilogue(w,&delta)) {
      if (i+1>=n || code[i+1]!=0xd65f03c0u || delta!=stp_size) return 0;
      continue;
    }
    if (writes_sp(w)) return 0;
  }
  if (entries!=1 || returns!=1 || !stack) return 0;
  *out_stack=stack;
  return 1;
}

static int scan_text(const uint32_t *text, size_t n, uint64_t text_addr,
                     uint64_t caller_addr, uint64_t caller_end,
                     uint64_t leaf_addr, uint64_t leaf_end) {
  unsigned entries=0;
  for (size_t i=0;i<n;i++) {
    uint64_t pc=text_addr+4*(uint64_t)i,to=0;
    int is_call=0;
    if (!decode_branch(text[i],pc,&to,&is_call)) continue;
    if (to<leaf_addr || to>=leaf_end) continue;
    if (pc>=leaf_addr && pc<leaf_end) continue;
    if (!is_call || to!=leaf_addr || pc<caller_addr || pc>=caller_end) return 0;
    entries++;
  }
  return entries==1;
}

static void self_test(void) {
  /* Valid minimal leaf: stp [sp,#-0x20]!; sub sp,#0x10; nop; nop; b self+0; mov sp,x29; ldp [sp],#0x20; ret */
  uint32_t ok[]={
    0xa9be7bfdu, 0xd10043ffu, 0xd503201fu, 0xd503201fu,
    0x14000000u, 0x910003bfu, 0xa8c27bfdu, 0xd65f03c0u
  };
  unsigned c=0,b=0,s=0;
  REQUIRE(audit_leaf(ok,8,0x10000,&c,&b,&s,NULL) && c==8 && b==1 && s==48);
  /* D-1: shifted sub sp, sp, #0x10, lsl #12 (64 KiB) must be refused. */
  uint32_t bad_shift[8]; memcpy(bad_shift,ok,sizeof ok); bad_shift[1]=0xd14043ffu;
  REQUIRE(!audit_leaf(bad_shift,8,0x10000,&c,&b,&s,NULL));
  /* D-1: mov sp, x8 must be refused. */
  uint32_t bad_mov[8]; memcpy(bad_mov,ok,sizeof ok); bad_mov[2]=0x9100011fu;
  REQUIRE(!audit_leaf(bad_mov,8,0x10000,&c,&b,&s,NULL));
  /* D-1: and sp, x8, #~0xf must be refused. */
  uint32_t bad_and[8]; memcpy(bad_and,ok,sizeof ok); bad_and[2]=0x927ced1fu;
  REQUIRE(!audit_leaf(bad_and,8,0x10000,&c,&b,&s,NULL));
  /* D-1: post-index negative stp x29, x30, [sp], #-0x10 must be refused. */
  uint32_t bad_post[8]; memcpy(bad_post,ok,sizeof ok); bad_post[2]=0xa8bf7bfdu;
  REQUIRE(!audit_leaf(bad_post,8,0x10000,&c,&b,&s,NULL));
  /* D-2: stack growth after a branch (inside loop) must be refused. */
  uint32_t bad_loop[9]={
    0xa9be7bfdu, 0xd503201fu, 0xd503201fu, 0xd503201fu,
    0x14000001u, 0xd10043ffu, 0x910003bfu, 0xa8c27bfdu, 0xd65f03c0u
  };
  REQUIRE(!audit_leaf(bad_loop,9,0x10000,&c,&b,&s,NULL));
  /* D-2: backward branch targeting prologue stack growth must be refused. */
  uint32_t bad_back[8]; memcpy(bad_back,ok,sizeof ok); bad_back[4]=0x17ffffffu; /* -> index 3 (start+12 < start+16) */
  REQUIRE(!audit_leaf(bad_back,8,0x10000,&c,&b,&s,NULL));
  /* D-3: indirect ret x8 must be refused. */
  uint32_t bad_ret[8]; memcpy(bad_ret,ok,sizeof ok); bad_ret[7]=0xd65f0100u;
  REQUIRE(!audit_leaf(bad_ret,8,0x10000,&c,&b,&s,NULL));
  /* D-3/D-4: indirect blr x0 and svc #0 must be refused. */
  uint32_t bad_blr[8]; memcpy(bad_blr,ok,sizeof ok); bad_blr[2]=0xd63f0000u;
  REQUIRE(!audit_leaf(bad_blr,8,0x10000,&c,&b,&s,NULL));
  uint32_t bad_svc[8]; memcpy(bad_svc,ok,sizeof ok); bad_svc[2]=0xd4000001u;
  REQUIRE(!audit_leaf(bad_svc,8,0x10000,&c,&b,&s,NULL));
  /* D-4: caller checks and global scan. */
  uint32_t caller_ok[]={
    0xa9be7bfdu, 0xd10043ffu, 0x94000010u, /* bl +0x40 -> 0x10048 */
    0x910003bfu, 0xa8c27bfdu, 0xd65f03c0u
  };
  REQUIRE(audit_caller(caller_ok,6,0x10000,0x10048,0x10068,&s) && s==48);
  /* Tail branch b _interpret in caller must be refused. */
  uint32_t caller_tail[6]; memcpy(caller_tail,caller_ok,sizeof caller_ok); caller_tail[2]=0x14000010u;
  REQUIRE(!audit_caller(caller_tail,6,0x10000,0x10048,0x10068,&s));
  /* Indirect blr x0 in caller must be refused. */
  uint32_t caller_blr[6]; memcpy(caller_blr,caller_ok,sizeof caller_ok); caller_blr[1]=0xd63f0000u;
  REQUIRE(!audit_caller(caller_blr,6,0x10000,0x10048,0x10068,&s));
  /* Backward branch crossing bl _interpret in caller must be refused. */
  uint32_t caller_loop[]={
    0xa9be7bfdu, 0xd10043ffu, 0x94000010u, 0x17ffffffu,
    0x910003bfu, 0xa8c27bfdu, 0xd65f03c0u
  };
  REQUIRE(!audit_caller(caller_loop,7,0x10000,0x10048,0x10068,&s));
  /* Global scan must reject a second caller of _interpret. */
  uint32_t text_dup[24]={0};
  text_dup[0]=0x94000010u; /* caller at 0x10000 -> 0x10040 */
  text_dup[4]=0x9400000cu; /* outside caller at 0x10010 -> 0x10040 */
  REQUIRE(!scan_text(text_dup,24,0x10000,0x10000,0x10010,0x10040,0x10060));
  text_dup[4]=0xd503201fu;
  REQUIRE(scan_text(text_dup,24,0x10000,0x10000,0x10010,0x10040,0x10060));
}

int main(int argc, char **argv) {
  self_test();
  FILE *f=fopen(argc>1 ? argv[1] : "build/langc","rb");
  REQUIRE(f && !fseek(f,0,SEEK_END));
  long length=ftell(f);
  REQUIRE(length>(long)sizeof(struct mach_header_64) && (uint64_t)length<=S9_IMAGE_MAX);
  rewind(f);
  unsigned char *image=malloc((size_t)length);
  REQUIRE(image && fread(image,1,(size_t)length,f)==(size_t)length && !fclose(f));
  size_t size=(size_t)length;

  struct mach_header_64 hdr;
  memcpy(&hdr,image,sizeof hdr);
  REQUIRE(hdr.magic==MH_MAGIC_64 && hdr.cputype==CPU_TYPE_ARM64 && hdr.filetype==MH_EXECUTE);
  REQUIRE(hdr.sizeofcmds<=size-sizeof hdr);

  static const char *const allowed[]={
    "__PAGEZERO","__TEXT","__DATA_CONST","__DATA","__LINKEDIT"
  };
  unsigned seen=0;
  int have_text=0,have_sym=0;
  uint64_t text_addr=0,text_size=0;
  uint32_t text_off=0;
  struct symtab_command sym={0};

  size_t off=sizeof hdr,left=hdr.sizeofcmds;
  for (uint32_t i=0;i<hdr.ncmds;i++) {
    struct load_command lc;
    REQUIRE(left>=sizeof lc);
    memcpy(&lc,image+off,sizeof lc);
    REQUIRE(lc.cmdsize>=sizeof lc && lc.cmdsize<=left && !(lc.cmdsize%8));
    if (lc.cmd==LC_SEGMENT_64) {
      struct segment_command_64 seg;
      REQUIRE(lc.cmdsize>=sizeof seg);
      memcpy(&seg,image+off,sizeof seg);
      unsigned k=0;
      while (k<5 && strncmp(seg.segname,allowed[k],sizeof seg.segname)) k++;
      REQUIRE(k<5 && !(seen&(1u<<k)));
      if (!k) REQUIRE(!seg.filesize);
      seen|=1u<<k;
      if (k==1) {
        size_t s_off=off+sizeof seg;
        REQUIRE(seg.nsects<=16 && lc.cmdsize==sizeof seg+seg.nsects*sizeof(struct section_64));
        for (uint32_t j=0;j<seg.nsects;j++) {
          struct section_64 sec;
          memcpy(&sec,image+s_off+j*sizeof sec,sizeof sec);
          if (!strncmp(sec.sectname,"__text",sizeof sec.sectname)) {
            REQUIRE(!have_text && !(sec.addr%4) && !(sec.size%4) && !(sec.offset%4) &&
                    sec.size && sec.offset<=size && sec.size<=size-sec.offset);
            text_addr=sec.addr;
            text_size=sec.size;
            text_off=sec.offset;
            have_text=1;
          }
        }
      }
    } else if (lc.cmd==LC_SYMTAB) {
      REQUIRE(!have_sym && lc.cmdsize==sizeof sym);
      memcpy(&sym,image+off,sizeof sym);
      have_sym=1;
    }
    off+=lc.cmdsize;
    left-=lc.cmdsize;
  }
  REQUIRE(!left && seen==0x1fu && have_text && have_sym);
  REQUIRE(sym.symoff<=size && (uint64_t)sym.nsyms*sizeof(struct nlist_64)<=size-sym.symoff);
  REQUIRE(sym.stroff<=size && sym.strsize<=size-sym.stroff && sym.strsize &&
          image[sym.stroff+sym.strsize-1]==0);

  uint64_t caller_addr=0,leaf_addr=0,caller_end=text_addr+text_size,leaf_end=text_addr+text_size;
  unsigned found_caller=0,found_leaf=0;
  for (uint32_t i=0;i<sym.nsyms;i++) {
    struct nlist_64 e;
    memcpy(&e,image+sym.symoff+(size_t)i*sizeof e,sizeof e);
    if ((e.n_type&N_STAB) || (e.n_type&N_TYPE)!=N_SECT || e.n_un.n_strx>=sym.strsize) continue;
    if (e.n_value<text_addr || e.n_value>=text_addr+text_size) continue;
    const char *name=(const char *)(image+sym.stroff+e.n_un.n_strx);
    if (!strcmp(name,"_run_reserved")) { caller_addr=e.n_value; found_caller++; }
    if (!strcmp(name,"_interpret")) { leaf_addr=e.n_value; found_leaf++; }
  }
  REQUIRE(found_caller==1 && found_leaf==1 && !(caller_addr%4) && !(leaf_addr%4));
  for (uint32_t i=0;i<sym.nsyms;i++) {
    struct nlist_64 e;
    memcpy(&e,image+sym.symoff+(size_t)i*sizeof e,sizeof e);
    if ((e.n_type&N_STAB) || (e.n_type&N_TYPE)!=N_SECT) continue;
    if (e.n_value>caller_addr && e.n_value<caller_end) caller_end=e.n_value;
    if (e.n_value>leaf_addr && e.n_value<leaf_end) leaf_end=e.n_value;
  }
  REQUIRE(caller_end>caller_addr && leaf_end>leaf_addr && !(caller_end%4) && !(leaf_end%4));

  size_t text_words=(size_t)(text_size/4);
  uint32_t *words=malloc(text_words*sizeof(uint32_t));
  REQUIRE(words);
  memcpy(words,image+text_off,text_words*sizeof(uint32_t));
  REQUIRE(scan_text(words,text_words,text_addr,caller_addr,caller_end,leaf_addr,leaf_end));

  unsigned count=0,back=0,caller_stack=0,leaf_stack=0;
  REQUIRE(audit_caller(words+(caller_addr-text_addr)/4,(size_t)((caller_end-caller_addr)/4),
                       caller_addr,leaf_addr,leaf_end,&caller_stack));
  REQUIRE(audit_leaf(words+(leaf_addr-text_addr)/4,(size_t)((leaf_end-leaf_addr)/4),
                     leaf_addr,&count,&back,&leaf_stack,stdout));
  REQUIRE(back==11 && caller_stack+leaf_stack<S9_PAGE);
  printf("engine instructions=%u backward=%u caller=%u leaf=%u calls=0\n",
         count,back,caller_stack,leaf_stack);
  free(words);
  free(image);
  return 0;
}
