/* Independent endpoint semantics. A free coordinate has value 1, between
   forced low (0) and forced high (2). Evaluate all 3^6 partial cells of
   two path names and two independent directed pairs. */
#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include "kernel/kernel.h"

static int low(int a, int b) { return a<b ? a : b; }
static int high(int a, int b) { return a>b ? a : b; }

static void dimensions(Kernel *k) {
  N *iv=node(k,INTERVAL,0), *dv=literal(k,SHAPE,1);
  N *i=push(k,"i",iv), *j=push(k,"j",iv);
  N *d=push(k,"d",dv), *e=push(k,"e",dv);
  N *meet=node(k,TMEET,2,d,e), *join=node(k,TJOIN,2,d,e);
  N *swap=node(k,REV,1,d);
  N *axis=node(k,MEET,2,i,j);
  N *p=node(k,P0,1,axis), *q=node(k,D1,1,meet);
  Cover *zero=face_nf(k,p), *one=face_nf(k,q);
  Cover *start=face_nf(k,node(k,D0,1,join));
  Cover *both=face_nf(k,node(k,AND,2,p,q));
  Cover *either=face_nf(k,node(k,OR,2,p,q));
  Twist *m=twist_nf(k,meet), *u=twist_nf(k,join);
  Twist *r=twist_nf(k,swap);
  assert(!allowed_map(r,0) && !allowed_map(r,1));
  assert(allowed_map(m,1) && allowed_map(u,1));
  for (int a=0;a<2;a++) {
    Twist *end=twist_nf(k,literal(k,TEND,a));
    assert(allowed_map(end,0) && !allowed_map(end,1));
  }
  const uint64_t bits[]={1,2,D_BIT(0),D_BIT(1),D_BIT(2),D_BIT(3)};
  for (int x=0;x<729;x++) {
    int n=x,v[6];
    Cell c={0,0};
    for (int a=0;a<6;a++,n/=3) {
      v[a]=n%3;
      if (v[a]==0) c.zero|=bits[a];
      if (v[a]==2) c.one|=bits[a];
    }
    int z=low(v[0],v[1])==0;
    int mp=low(v[2],v[4]), mn=high(v[3],v[5]);
    int up=high(v[2],v[4]), un=low(v[3],v[5]);
    int o=mp==2 && mn==0;
    assert(cover_forced(zero,c)==z && cover_forced(one,c)==o);
    assert(cover_forced(start,c)==(up==0 && un==2));
    assert(cover_forced(both,c)==(z && o) && cover_forced(either,c)==(z || o));
    assert(cover_forced(&r->pos,c)==(v[3]==2) && cover_forced(&r->neg,c)==(v[2]==2));
    assert(cover_forced(&m->pos,c)==(mp==2) && cover_forced(&m->neg,c)==(mn==2));
    assert(cover_forced(&u->pos,c)==(up==2) && cover_forced(&u->neg,c)==(un==2));
  }
  /* Simultaneous substitution exchanges live names without capturing
     the second replacement inside the first. Check both sorts together. */
  N *body=node(k,AND,2,p,q);
  N *fn=bind(k,LAM,iv,i,bind(k,LAM,iv,j,bind(k,LAM,dv,d,bind(k,LAM,dv,e,body))));
  N *args[]={j,i,e,d};
  assert(same(k,NULL,open_many(k,fn,args,4),body));
  N *ordered=node(k,AND,2,node(k,P1,1,i),node(k,D0,1,d));
  fn=bind(k,LAM,iv,i,bind(k,LAM,iv,j,bind(k,LAM,dv,d,bind(k,LAM,dv,e,ordered))));
  N *v=open_many(k,fn,args,4);
  assert(!same(k,NULL,ordered,v));
  assert(same(k,NULL,v,node(k,AND,2,node(k,P1,1,j),node(k,D0,1,e))));
}

static void cover_commutativity(void) {
  Cover a={0}, b={0}, c={0}, ab={0}, ba={0};
  for (unsigned m=0;m<64;m++) {
    uint64_t zero=UINT64_C(1), one=0;
    for (unsigned k=0;k<6;k++) {
      if ((m>>k)&1U) one|=UINT64_C(1)<<(k+1);
      else zero|=UINT64_C(1)<<(k+1);
    }
    a.a[a.n++]=(Cell){zero,one};
  }
  b.a[0]=(Cell){UINT64_C(1)<<7,0};
  b.a[1]=(Cell){UINT64_C(1),0};
  b.n=2;
  assert(cover_or(&ab,&a,&b) && cover_or(&ba,&b,&a));
  assert(ab.n==2 && ba.n==2 && cover_equal(&ab,&ba,(Cell){0,0}));
  c.a[0]=(Cell){UINT64_C(1)<<7,0};
  c.n=1;
  assert(!cover_or(&ab,&a,&c) && !cover_or(&ba,&c,&a));

  a.n=0;
  uint64_t y=UINT64_C(1)<<8, x=UINT64_C(1)<<9;
  uint64_t z0=UINT64_C(1)<<10, z1=UINT64_C(1)<<11;
  for (unsigned mask=0;mask<256 && a.n<63;mask++) {
    unsigned bits=0;
    for (unsigned k=0;k<8;k++) bits+=(mask>>k)&1U;
    if (bits==4) a.a[a.n++]=(Cell){0,y|(uint64_t)mask};
  }
  assert(a.n==63);
  a.a[a.n++]=(Cell){0,x};
  b.a[0]=(Cell){0,x|z0};
  b.a[1]=(Cell){0,x|z1};
  b.n=2;
  assert(cover_and(&ab,&a,&b) && cover_and(&ba,&b,&a));
  assert(ab.n==2 && ba.n==2 && cover_equal(&ab,&ba,(Cell){0,0}));
  a.a[63]=(Cell){0,y|UINT64_C(0xf0)};
  b.a[0]=(Cell){0,z0};
  b.a[1]=(Cell){0,z1};
  assert(!cover_and(&ab,&a,&b) && !cover_and(&ba,&b,&a));
}

int main(void) {
  Kernel k={0};
  jmp_buf fail;
  k.abort=&fail;
  k.file="test/m0-dim.c";
  k.conversion_limit=k.fuel=CHECK_FUEL;
  arena_init(&k.arena,(size_t)ARENA_MB<<20);
  if (setjmp(fail)) return 1;
  dimensions(&k);
  cover_commutativity();
  arena_release(&k.arena);
  puts("mixed faces and directed coordinates on 729 cells passed");
  return 0;
}
