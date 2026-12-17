#include "run/private.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>

void observe_step(Kernel *k, StepKind kind, uint64_t detail) {
  journal_step(k->execution->journal,kind,k->budget-k->fuel,k->conversions,
               k->depth,k->serial,(unsigned)k->done,detail);
}

/* All of this data has already been consumed by the local driver.
   Preserve sidecars, evidence and expected statements by value. */
static int bind_replay(Execution *e, const Replay *r) {
  if (r->spec_file) {
    const char *input=r->certificate || r->proposal ? r->proof_input : r->spec;
    if (!input) return 0;
    stamp(e,r->proposal ? "proposal" : r->certificate ? "certificate" : "specification",
          run_hash(input,(uint32_t)strlen(input)));
  }
  if (r->goal_file) {
    if (!r->name || !r->expected[0] || (r->offline && !r->original)) return 0;
    note(e,"expected ");
    hex_data(e,r->name,strlen(r->name));
    note(e," %s\n",r->expected);
  }
  if (r->original) {
    note(e,"evidence_bytes %zu\n",r->length);
    stamp(e,"evidence",run_hash(r->original,(uint32_t)r->length));
  }
  if (r->contract) stamp(e,"contract",run_hash(r->contract,(uint32_t)strlen(r->contract)));
  if (r->binding[0]) note(e,"binding %s\nsemantics %s\n",r->binding,r->semantics);
  return 1;
}

static int numeric(Execution *e) {
  char *end=NULL;
  errno=0;
  unsigned long long x=strtoull(e->response,&end,10);
  if (errno || end==e->response || strcmp(end,"\n")) return 0;
  return journal_bind(e->journal,e->response,e->received) &&
         scalar_trace(e->run,&e->image,e->index,"wwwwwwwwwwww",~0u,
                      e->projection,e->projection,x,e->bound);
}

int execution_public(Execution *e, const Kernel *k, const Replay *r, int result) {
  if (!e->entered || result==2 || fflush(stdout) || ferror(stdout) ||
      fseek(e->capture,0,SEEK_SET)) return 0;
  e->received=fread(e->response,1,sizeof e->response,e->capture);
  if (ferror(e->capture) || e->received>RUN_OUTPUT ||
      memchr(e->response,0,e->received)) return 0;
  e->response[e->received]=0;
  if (!journal_end(e->journal,k->budget-k->fuel,k->conversions,k->depth)) return 0;

  if (r && !bind_replay(e,r)) return 0;
  if (!e->image.count) stamp_definition(e,e->selected ? e->selected : r ? r->name : NULL);
  note(e,"check fuel=%u conversion=%u steps=%u conversions=%u depth=%u declarations=%zu\n",
       k->budget,k->conversion_limit,k->budget-k->fuel,k->conversions,k->depth,k->done);
  stamp(e,"journal",journal_digest(e->journal));
  if (k->diag.set) note(e,"diagnostic %s\n",k->diag.code);
  note(e,"exit %d\nresponse_bytes %zu\n",result,e->received);
  /* The response is locally generated text. The length includes its
     final newline. It carries the verdict, theorem, assumptions,
     dependencies, witness or full visible event sequence as applicable. */
  note(e,"%s",e->response);
  if (!result && !strcmp(e->command,"trace-eval") &&
      !service_rows(e->run,e->response,e->event_count,e->event_args,&e->service)) return 0;
  int projected=!strcmp(e->command,"eval") || !strcmp(e->command,"machine");
  if (projected && ((result && e->received) || (!result && !e->image.count))) return 0;
  if (e->image.count) {
    if (result || !numeric(e)) return 0;
  } else if (!journal_response(e->journal,e->response,e->received,(unsigned)result,e->bound)) {
    fputs("langc: RUN_BOUND: public schedule exceeds row bound\n",stderr);
    return 0;
  }
  if (!run_valid(e->run)) return 0;
  if (!seal_statement(e)) {
    fputs("langc: RUN_STATEMENT: public statement differs\n",stderr);
    return 0;
  }
  return 1;
}
