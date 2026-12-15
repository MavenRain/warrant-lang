/* The sidecar names declarations and parameters. Only their resolved
   indices can reach a proof. Bind the original bytes before splitting. */
#include <string.h>
#include "flow/flow.h"

void spec_fail(Flow *f, Site site, const char *code, const char *reason) {
  CToken at={.start=site.start,.end=site.end,.line=site.line,.col=1};
  f->c.k->file=f->spec_file;
  flow_fail(f,&at,code,reason);
}

static unsigned parameter(Flow *f, Site at, CFunction *fn, const char *name) {
  for (unsigned j=0;j<fn->nargs;j++)
    if (!strcmp(fn->params[j]->word,name)) return j;
  spec_fail(f,at,"BAD_SPEC","expected a parameter of this definition");
  return 0;
}

static void clause(Flow *f, Site at, unsigned n, char **word) {
  if (n<2) spec_fail(f,at,"BAD_SPEC","missing function name");
  unsigned i=0;
  while (i<f->c.nfunctions && strcmp(f->c.functions[i].name->word,word[1])) ++i;
  if (i==f->c.nfunctions) spec_fail(f,at,"BAD_SPEC","unknown definition");
  Routine *r=&f->routine[i];
  CFunction *fn=r->signature;
  Contract *c=&r->spec;
  if (r->loop.head) loop_clause(f,r,at,n,word);
  else if (n==4 && !strcmp(word[0],"requires") && !strcmp(word[2],"nonzero")) {
    if (c->pre.line) spec_fail(f,at,"BAD_SPEC","duplicate precondition");
    c->pre=at;
    c->nonzero=parameter(f,at,fn,word[3]);
    if (c_width(fn->types[c->nonzero])<32)
      spec_fail(f,at,"C_CONTRACT","require an unsigned 32 or 64 bit parameter");
  } else if (n==5 && !strcmp(word[0],"ensures") &&
             (!strcmp(word[2],"quotient") || !strcmp(word[2],"modulus"))) {
    if (c->post.line) spec_fail(f,at,"BAD_SPEC","duplicate postcondition");
    c->post=at;
    c->op=!strcmp(word[2],"quotient") ? "quotient" : "modulus";
    c->x=parameter(f,at,fn,word[3]);
    c->d=parameter(f,at,fn,word[4]);
    if (fn->types[c->x]!=U64 || fn->types[c->d]!=U64 || fn->result!=U64)
      spec_fail(f,at,"C_CONTRACT","binary postconditions require uint64_t");
  } else spec_fail(f,at,"BAD_SPEC","unknown contract clause");
  c_print(&f->c.evidence,"annotation line=%u bytes=%u:%u function=%u %s\n",
          at.line,at.start,at.end,i,word[0]);
}

void flow_contracts(Flow *f, Replay *r) {
  if (!r->spec_file) return;
  f->spec_file=r->spec_file;
  f->spec=r->spec;
  for (const unsigned char *p=(const unsigned char *)f->spec_file; *p; p++)
    if (*p<' ' || *p>126) refuse(f->c.k,"BAD_SPEC","printable ASCII sidecar path required");
  c_print(&f->c.evidence,"annotations %lu:%s %s %lu\n%s\n",
    (unsigned long)strlen(f->spec_file),f->spec_file,r->spec_hash,
    (unsigned long)strlen(f->spec),f->spec);
  char *copy=flow_text(f,"%s",f->spec);
  Site at={.line=1};
  while (copy[at.start]) {
    char *word[10]={copy+at.start};
    unsigned n=1;
    for (at.end=at.start;copy[at.end]!='\n';++at.end) {
      char b=copy[at.end];
      if (b==' ') {
        if (n==10 || !*word[n-1] || copy[at.end+1]==' ' || copy[at.end+1]=='\n')
          spec_fail(f,at,"BAD_SPEC","expected words separated by a single space");
        copy[at.end]=0;
        word[n++]=copy+at.end+1;
      } else if (b<'!' || b>'~') spec_fail(f,at,"BAD_SPEC","expected ASCII lines with final LF");
    }
    copy[at.end]=0;
    if (!*word[0]) spec_fail(f,at,"BAD_SPEC","empty clause");
    clause(f,at,n,word);
    ++at.line;
    at.start=at.end+1;
  }
}

const char *zero_test(Flow *f, CType type, const char *x) {
  unsigned w=c_width(type);
  return flow_text(f,"(equal%u %s zero%u)",w,x,w);
}

/* Pairing schedules gives one independent projection per pure operand.
   The callee starts only after every argument has finished. */
Value flow_call(PathState *p, CExpr *x, Detail *d) {
  Flow *f=p->f;
  Routine *to=&f->routine[d->callee];
  CFunction *fn=to->signature;
  Contract *c=&to->spec;
  Value arg[C_ARGS], tuple={0};
  const char *type=flow_type(x->type), *args="", *product=NULL;
  for (unsigned i=0;i<fn->nargs;i++) {
    const char *b=flow_type(fn->types[i]);
    arg[i]=flow_value(p,d->args[i]);
    args=flow_text(f,"%s %s",args,arg[i].value);
    if (!i) {
      tuple=arg[i];
      product=b;
      continue;
    }
    const char *pair=flow_text(f,"(Prod %s %s)",product,b);
    tuple.proof=flow_text(f,"(combine %s %s %s (fun x y => pair x y) %s %s %s %s)",
        product,b,pair,tuple.value,arg[i].value,tuple.proof,arg[i].proof);
    tuple.value=flow_text(f,"(pair %s %s)",tuple.value,arg[i].value);
    product=pair;
  }
  const char *h="";
  if (c->pre.line) {
    unsigned j=c->nonzero;
    const char *proof=flow_nonzero(p,d->args[j],arg[j]);
    if (!proof) flow_fail(f,x->site,"FLOW_PRE",
        flow_text(f,"%s requires nonzero %s after parameter conversion",
                  fn->name->word,fn->params[j]->word));
    c_print(&f->c.evidence,"obligation #%u site=%u:%u nonzero #%u by %s pre=%u\n",
        x->id,x->site->line,x->site->col,d->args[j]->id,proof,c->pre.line);
    h=flow_text(f," %s",proof);
  }
  const char *v=flow_text(f,"(value%u%s)",d->callee,args);
  const char *q=flow_text(f,"(safe%u%s%s)",d->callee,args,h);
  if (c->post.line)
    q=flow_text(f,"(demand %s %s (Path %s %s (%s %s %s)) (post%u%s%s) %s)",
       type,v,type,v,c->op,arg[c->x].value,arg[c->d].value,d->callee,args,h,q);
  if (product) q=flow_text(f,"(followed %s %s %s %s %s %s)",
       product,type,tuple.value,v,tuple.proof,q);
  return (Value){.value=v,.proof=q};
}
