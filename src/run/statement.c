#include "run/private.h"
#include "front/front.h"
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#define U(x) ((unsigned long long)(x))

void note(Execution *e, const char *format, ...) {
  if (e->failed) return;
  va_list ap;
  va_start(ap,format);
  int n=vsnprintf(e->text+e->length,RUN_TEXT+1-e->length,format,ap);
  va_end(ap);
  if (n<0 || (size_t)n>RUN_TEXT-e->length) e->failed=1;
  else e->length+=(size_t)n;
}

void hex_data(Execution *e, const void *data, size_t n) {
  static const char digits[]="0123456789abcdef";
  const unsigned char *p=data;
  if (n>(RUN_TEXT-e->length)/2) { e->failed=1; return; }
  for (size_t i=0; i<n; ++i) {
    e->text[e->length++]=digits[p[i]>>4];
    e->text[e->length++]=digits[p[i]&15];
  }
  e->text[e->length]=0;
}

void stamp(Execution *e, const char *name, Hash x) {
  note(e,"%s ",name);
  hex_data(e,x.bytes,64);
  note(e,"\n");
}

void execution_source(Execution *e, const Kernel *k) {
  e->entered=1;
  e->source=run_hash(k->source,(uint32_t)k->source_len);
  stamp(e,"source",e->source);
  note(e,"source_bytes %zu\n",k->source_len);
}

/* Same definition across commands, row bounds and disclosure choices.
   Bind the entire enclosing source, including all dependencies. */
void stamp_definition(Execution *e, const char *name) {
  unsigned char data[200];
  if (!name) name="";
  Hash prelude=run_hash(domain_source,(uint32_t)domain_source_len);
  Hash symbol=run_hash(name,(uint32_t)strlen(name));
  memcpy(data,"W10-DEF1",8);
  memcpy(data+8,prelude.bytes,64);
  memcpy(data+72,e->source.bytes,64);
  memcpy(data+136,symbol.bytes,64);
  stamp(e,"definition",run_hash(data,sizeof data));
}

int seal_statement(Execution *e) {
  const Run *r=e->run;
  if (!run_digest(r,&e->shape)) return 0;
  stamp(e,"constraints",e->shape);
  note(e,"rows %u live=%u equations=%u terms=%u\nend\n",
       r->n,r->live,r->equations,r->terms);
  if (e->failed || (e->purpose!=STATEMENT &&
      (e->expected_length!=e->length || memcmp(e->expected,e->text,e->length)))) return 0;
  e->ready=1;
  return 1;
}

static void program_hashes(Execution *e, const Module *m, const Entry *fn) {
  note(e,"export %s index=%zu\n",fn->name,fn->definition);
  stamp_definition(e,fn->name);
  stamp(e,"machine",run_hash(m->bytes,(uint32_t)m->size));
  note(e,"module_bytes %zu steps=%llu frames=%llu stack=%llu allocated=%llu\n",
       m->size,U(fn->steps),U(fn->frames),U(fn->stack_bytes),U(fn->allocated));
}

/* eval and machine have public arguments. Bind their actual response
   to the scalar relation for the source-matched validated bytecode.
   Run module validation on an isolated scratch kernel so observation
   adds no fuel, arena allocation or journal events to the live run. */
void execution_projection(Plan *p, const Module *m, char **arguments) {
  Kernel *k=p->k;
  Execution *e=k->execution;
  size_t id=0;
  while (id<p->count && strcmp(p->entries[id].name,arguments[0])) ++id;
  if (id==p->count) refuse(k,"CHECK_INTERNAL","missing projection");
  const Entry *fn=p->entries+id;
  for (unsigned j=0; j<fn->arity; ++j)
    e->projection[j]=decimal_word(k,arguments[j+1]);
  Kernel scratch={0};
  jmp_buf failure;
  scratch.abort=&failure;
  scratch.file=k->file;
  scratch.name=fn->name;
  scratch.defs=k->defs;
  scratch.done=k->done;
  scratch.prelude_count=k->prelude_count;
  scratch.fuel=scratch.budget=CHECK_FUEL;
  scratch.conversion_limit=CHECK_FUEL;
  arena_init(&scratch.arena,(size_t)ARENA_MB<<20);
  if (setjmp(failure)) {
    int host=scratch.arena.host_failure;
    arena_release(&scratch.arena);
    if (host) {
      k->arena.host_failure=1;
      longjmp(*k->abort,1);
    }
    refuse(k,"CHECK_INTERNAL","projection validation failed");
  }
  Plan copy=*p;
  copy.k=&scratch;
  Image image=validate_module(&copy,m,m->bytes,m->size);
  size_t fn_bytes=image.count*sizeof(Function);
  size_t code_bytes=image.used*sizeof(Decoded);
  Function *fns=fn_bytes ? malloc(fn_bytes) : NULL;
  Decoded *code=code_bytes ? malloc(code_bytes) : NULL;
  if ((fn_bytes && !fns) || (code_bytes && !code)) {
    free(fns);
    free(code);
    arena_release(&scratch.arena);
    k->arena.host_failure=1;
    longjmp(*k->abort,1);
  }
  if (fn_bytes) memcpy(fns,image.functions,fn_bytes);
  if (code_bytes) memcpy(code,image.code,code_bytes);
  arena_release(&scratch.arena);
  free(e->image.functions);
  free(e->image.code);
  e->image.functions=fns;
  e->image.code=code;
  e->image.count=image.count;
  e->image.used=image.used;
  e->index=id;
  program_hashes(e,m,fn);
}

/* This path runs in the checked launch adapter. All schema, manifest,
   module and capacity checks precede it. The private tuple has already
   been decoded for a prover. No proof work runs inside the reservation. */
void execution_launch(Request *r, const Module *m, const uint64_t *offered,
                      const unsigned char *wire, size_t n, const uint64_t *values) {
  Kernel *k=r->k;
  Execution *e=k->execution;
  if (e->arity!=r->entry->arity) refuse(k,"RUN_ARGUMENT","one disclosure per argument");
  uint64_t answer=decimal_word(k,e->result);
  uint64_t known[MAX_ARGS]={0}, check;
  unsigned visible=0;
  unsigned char in[INPUT_CAP], out[OUTPUT_CAP];
  program_hashes(e,m,r->entry);
  note(e,"%s",r->manifest);
  note(e,"offered memory=%llu stack=%llu fuel=%llu native=%llu\n",
       U(offered[0]),U(offered[1]),U(offered[2]),U(offered[3]));
  for (unsigned j=0; j<e->arity; ++j) {
    if (!strcmp(e->arguments[j],"private")) note(e,"input %u private\n",j);
    else {
      visible|=1u<<j;
      known[j]=decimal_word(k,e->arguments[j]);
      note(e,"input %u %llu\n",j,U(known[j]));
      if (values && known[j]!=values[j]) refuse(k,"RUN_INPUT","public argument differs");
    }
  }
  /* Validate public values and the complete canonical output wire. */
  (void)put_tuple(r,0,known,in);
  size_t width=put_tuple(r,1,&answer,out);
  read_tuple(r,1,out,width,&check);
  const char *kind=r->schema[e->arity+1]=='s' ? (answer ? "SUCCESS" : "FAILURE") : "RETURN";
  note(e,"events none\nresult %s %llu\nwire ",kind,U(answer));
  hex_data(e,out,width);
  note(e,"\n");
  if (!scalar_trace(e->run,&r->image,r->index,r->schema,visible,known,known,answer,e->bound))
    refuse(k,"RUN_BOUND","cannot fit the validated scalar schedule");
  if (!seal_statement(e)) refuse(k,"RUN_STATEMENT","public statement differs");
  if (e->purpose!=PROVE_RUN) return;
  run_free(e->run);
  e->run=NULL;
  uint64_t actual=run_reserved(r,wire,n,values);
  if (actual!=answer) refuse(k,"RUN_RESULT","checked launch differs");
  e->run=run_new();
  Hash shape;
  if (!e->run ||
      !scalar_trace(e->run,&r->image,r->index,r->schema,visible,known,values,actual,e->bound) ||
      !run_digest(e->run,&shape) || !hash_same(shape,e->shape) || !run_valid(e->run))
    refuse(k,"CHECK_INTERNAL","scalar trace and checked launch disagree");
}
