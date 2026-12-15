/* Independent finite checks. These results never enter a proof record. */
static unsigned at(unsigned table, unsigned slot) {
  return (table >> slot) & 1u;
}

/* Index a postcondition by 2*p(0)+p(1). Pack k(0) in the low nibble. */
static unsigned compose_answers(unsigned c, unsigned k) {
  unsigned table=0;
  for (unsigned p=0;p<4;p++) {
    unsigned row=2*at(k,p)+at(k,p+4);
    table|=at(c,row)<<p;
  }
  return table;
}

static void check_commands(void) {
  unsigned leaf0=12, leaf1=10, ret=leaf0+16*leaf1;
  unsigned bind[16][256];
  for (unsigned c=0;c<16;c++) {
    for (unsigned k=0;k<256;k++) bind[c][k]=compose_answers(c,k);
    CHECK(bind[c][ret]==c);
  }
  for (unsigned k=0;k<256;k++) {
    CHECK(bind[leaf0][k]==k%16 && bind[leaf1][k]==k/16);
    CHECK(bind[0][k]==0 && bind[15][k]==15);
    for (unsigned l=0;l<256;l++) {
      unsigned kl=bind[k%16][l]+16*bind[k/16][l];
      for (unsigned c=0;c<16;c++) CHECK(bind[bind[c][k]][l]==bind[c][kl]);
    }
  }
}

/* State bits store f(0), f(1), g(0), g(1) and the private flag. */
static unsigned compose_bits(unsigned f, unsigned g) {
  return at(f,at(g,0))+2*at(f,at(g,1));
}

static unsigned product(unsigned x, unsigned y) {
  unsigned f=compose_bits(x,y), g=compose_bits(y>>2,x>>2);
  return f+4*g+((x^y)&16);
}

static unsigned view(unsigned x) {
  return at(x,0)+2*at(x,2);
}

static void check_contexts(void) {
  unsigned table[32][32], idle=10, left=8, right=2, push_right=11, push_left=14;
  for (unsigned x=0;x<32;x++) {
    CHECK(product(x,idle)==x && product(idle,x)==x);
    CHECK(view(product(x,left))==view(x) && view(product(right,x))==view(x));
    for (unsigned y=0;y<32;y++) {
      table[x][y]=product(x,y);
      CHECK((table[x][y]&15)==product(x&15,y&15));
    }
  }
  CHECK(view(table[left][push_right])==0 && view(push_right)==1);
  CHECK(view(table[push_left][right])==0 && view(push_left)==2);
  CHECK(view(table[push_right][left])==1);
  unsigned related=0;
  for (unsigned x=0;x<32;x++) {
    for (unsigned y=0;y<32;y++) {
      int same=1;
      for (unsigned a=0;a<32;a++) {
        CHECK(table[a][table[x][y]]==table[table[a][x]][y]);
        for (unsigned b=0;b<32;b++) {
          unsigned u=table[a][table[x][b]], v=table[a][table[y][b]];
          if (view(u)!=view(v)) same=0;
        }
      }
      CHECK(same==((x&15)==(y&15)));
      related+=same;
    }
  }
  CHECK(related==64);
}
