/* The proposer cannot add assumptions or supply Warrant code. Parse
   exactly four rows, elaborate each to a local path and compose them
   against the independent source statement. */
#include <string.h>
#include "c11/c11.h"

typedef struct {
  Kernel *k;
  const char *cursor;
} Reader;
typedef struct {
  char word[3], branch[5], head[3][3], distinct[2];
} Proposal;

static void expect(Reader *r, const char *s) {
  size_t n=strlen(s);
  if (strncmp(r->cursor,s,n)) refuse(r->k,"BAD_CERT","missing row, bad order or separator");
  r->cursor+=n;
}

static void digits(Reader *r, char *out, unsigned count, const char *alphabet) {
  for (unsigned i=0;i<count;i++) {
    char c=*r->cursor;
    if (!c || !strchr(alphabet,c)) refuse(r->k,"BAD_CERT","unknown certificate atom");
    out[i]=c;
    ++r->cursor;
  }
}

static void read_proposal(CUnit *u, const char *text, Proposal *q) {
  Reader r={u->k,text};
  char hash[64];
  expect(&r,"source ");
  digits(&r,hash,64,"0123456789abcdef");
  expect(&r,"\nscan 1\nword ");
  digits(&r,q->word,3,"012");
  expect(&r,"\nbranch ");
  digits(&r,q->branch,5,"01");
  expect(&r,"\ninvariant");
  for (unsigned j=0;j<3;j++) {
    expect(&r," ");
    digits(&r,q->head[j],3,"zxysr");
  }
  expect(&r,"\napart ");
  digits(&r,q->distinct,2,"01");
  expect(&r,"\n");
  if (*r.cursor) refuse(u->k,"BAD_CERT","trailing proposal bytes");
  if (memcmp(hash,u->hash,64)) refuse(u->k,"STALE","certificate source differs");
}

static const char *word(char c) {
  return c=='0' ? "zero64" : c=='1' ? "one64" : "two64";
}

static const char *symbol(char c) {
  switch (c) {
    case 'x': return "x";
    case 'y': return "y";
    case 's': return "(add64 x y)";
    case 'r': return "(add64 y x)";
    default: return "zero64";
  }
}

static void head(CText *s, Proposal *q, unsigned i) {
  c_print(s,"(headAt %s %s %s %s)",word(q->word[i]),symbol(q->head[i][0]),
          symbol(q->head[i][1]),symbol(q->head[i][2]));
}

void scan_certificate(C11 *p, const char *text) {
  CUnit *u=&p->unit->c;
  CText *s=&u->terms;
  Proposal q;
  const char *source_file=u->k->file;
  if (p->unit->request->spec_file) u->k->file=p->unit->request->spec_file;
  read_proposal(u,text,&q);
  for (const char *a=text;*a;) {
    const char *b=strchr(a,'\n');
    if (!b) refuse(u->k,"BAD_CERT","no final LF");
    c_print(s,"-- %.*s\n",(int)(b-a),a);
    a=b+1;
  }
  u->k->file=source_file;
  const char *w0=word(q.word[0]), *w1=word(q.word[1]), *w2=word(q.word[2]);
  c_print(s,"def certWords : Path Indices (indices sourceIndex)\n"
          "  (pair %s (pair %s %s)) := exactCounters sourceIndex sourceStart\n",w0,w1,w2);
  c_print(s,"def certBranches : Path Tests (guardValues (indices sourceIndex))\n"
          "  (pair (pair (pair b%c b%c) (pair b%c b%c)) b%c) :=\n"
          "  compose Tests (guardValues (indices sourceIndex)) (guards %s %s %s) testTable\n"
          "    (fun j => guardValues (certWords @ j)) decisions\n",
          q.branch[0],q.branch[1],q.branch[2],q.branch[3],q.branch[4],w0,w1,w2);
  c_print(s,"def certInvariant : (x y : U64) -> Path (Prod Heads U64)\n"
          "  (reached (headAt sourceIndex zero64 (sourceLeft x y) (sourceRight x y)))\n"
          "  (pair (pair ");
  head(s,&q,0);
  c_print(s," (pair ");
  head(s,&q,1);
  c_print(s," ");
  head(s,&q,2);
  c_print(s,")) %s) :=\n",symbol(q.head[2][0]));
  c_print(s,"  fun x y => propagate scanStep\n"
          "    (headAt sourceIndex zero64 (sourceLeft x y) (sourceRight x y))\n"
          "    (headAt %s zero64 (sourceLeft x y) (sourceRight x y))\n"
          "    (middle (sourceLeft x y) (sourceRight x y))\n"
          "    (headAt %s (add64 (sourceLeft x y) (sourceRight x y)) zero64 zero64)\n"
          "    (fun j => headAt (first (certWords @ j)) zero64 (sourceLeft x y) (sourceRight x y))\n"
          "    (atHeads add64 (sourceLeft x y) (sourceRight x y)\n"
          "      (pair (add64 zero64 one64) (add64 one64 one64))\n"
          "      (guards %s %s %s) nextWords\n"
          "      (compose Tests (guards %s %s %s) (guardValues (indices sourceIndex))\n"
          "        (pair (pair (pair b%c b%c) (pair b%c b%c)) b%c)\n"
          "        (invert Tests (guardValues (indices sourceIndex)) (guards %s %s %s)\n"
          "          (fun j => guardValues (certWords @ j)))\n"
          "        certBranches))\n",
          w0,w2,w0,w1,w2,w0,w1,w2,
          q.branch[0],q.branch[1],q.branch[2],q.branch[3],q.branch[4],w0,w1,w2);
  c_print(s,"def certApart : (v : Cells) -> Path Preserved (frameValues v (indices sourceIndex))\n"
          "  (pair (pair b%c b%c) (pair (second v) (first v))) :=\n"
          "  fun v => compose Preserved (frameValues v (indices sourceIndex))\n"
          "    (frames v (lowBit %s) (lowBit %s))\n"
          "    (pair (pair b0 b1) (pair (second v) (first v)))\n"
          "    (fun j => frameValues v (certWords @ j)) (apart v)\n",
          q.distinct[0],q.distinct[1],w0,w1);
  c_print(s,"def scanDerivation : (x y : U64) -> Path ScanEvidence\n"
          "  (observations sourceIndex (sourceLeft x y) (sourceRight x y))\n"
          "  (requirements (sourceLeft x y) (sourceRight x y)) :=\n"
          "  fun x y (i : I) => pair (certWords @ i) (pair (certBranches @ i)\n"
          "    (pair (certInvariant x y @ i) (certApart (pair (sourceLeft x y) (sourceRight x y)) @ i)))\n");
}
