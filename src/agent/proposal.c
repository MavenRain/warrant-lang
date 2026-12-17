/* The local job accepts one new declaration in an existing M1 context. */
#include <string.h>
#include "agent/agent.h"
#include "front/front.h"

static const char profile[]=
  "bd297a81fd0d61c44173f5011dc383f8d50bf36d4213a7cc9bd7d701b1cc146c";
static const LocalClaim claims[]={
  {"carryLaw","profiles/carry.c","kernel/goals/m1/carryLaw.goal",
   "4f6005ad56436171bc175dbb8a1ad69bcbafb628033300b9b148e2132f54c666",profile,
   "5b42f7856d8bb66faa14eb923e01ade7a682651a2cb889aef8f58c77ad2c0f76"},
  {"zeroWitness","test/m1/bad-source.c","kernel/goals/m1/zeroWitness.goal",
   "c275a0ab7d06f166edffe1ff1507794e114daf9af4d9bb7a56c45573d290f843",profile,
   "26ca98ab80aeb81dbf680f185faa87947f9f1bfc0ce21321429a9f9b57450f9e"}
};

const LocalClaim *local_claim(const char *name) {
  for (size_t i=0;i<sizeof claims/sizeof *claims;i++)
    if (!strcmp(name,claims[i].name)) return claims+i;
  return NULL;
}

void check_pins(Kernel *k, const Replay *r) {
  const AgentRequest *a=r->agent;
  const LocalClaim *c=a ? a->claim : local_claim("carryLaw");
  if (strcmp(c->name,r->name) || (r->proposal && strcmp(r->name,"carryLaw")))
    refuse(k,"STALE","wrong local claim");
  if (strcmp(c->file,k->file) || strcmp(c->source,r->source) ||
      (a && strcmp(a->source,c->source)))
    refuse(k,"STALE","C source differs from local pin");
  if (strcmp(c->profile,r->profile) || (a && strcmp(a->profile,c->profile)))
    refuse(k,"STALE","profile differs from local pin");
  if (strcmp(c->goal,r->expected) || (a && strcmp(a->goal,c->goal)))
    refuse(k,"STALE","statement differs from local pin");
}

/* This text comes from the checked M1 translation and locked library.
   Remove the original proof and all later claims that rely on it. */
void replace_proof(Kernel *k, Replay *r) {
  const char *cut=strstr(k->source,"\ndef carryLaw :");
  if (!cut || strstr(cut+1,"\ndef carryLaw :"))
    refuse(k,"CHECK_INTERNAL","expected one carryLaw template");
  r->template_source=cut+1;
  size_t prefix=(size_t)(cut+1-k->source), n=strlen(r->proof_input);
  if (prefix>SOURCE_MAX_BYTES || n>SOURCE_MAX_BYTES-prefix)
    refuse(k,"CHECK_LIMIT","combined proof program exceeds 1 MiB");
  char *text=allocate(k,prefix+n+1);
  memcpy(text,k->source,prefix);
  memcpy(text+prefix,r->proof_input,n+1);
  k->source=text;
  k->source_len=prefix+n;
}

/* The template supplies no definitions to the checker. Compare its
   syntax first. certify also independently reconstructs the goal digest
   with its complete statement dependencies and C binding. */
void parse_proposal(Kernel *k, const Replay *r) {
  DeclList reference={0};
  TokenList tokens;
  if (!lex_source(&k->arena,k->file,r->template_source,strlen(r->template_source),
                  &tokens,&k->diag) ||
      !parse_source(&k->arena,k->file,ORIGIN_PROGRAM,&tokens,&reference,&k->diag))
    longjmp(*k->abort,1);
  if (!reference.count || strcmp(reference.items[0].name,r->name))
    refuse(k,"CHECK_INTERNAL","missing carry statement");
  const char *file=k->file;
  k->file=k->spec_file;
  size_t before=k->decls.count;
  if (!lex_source(&k->arena,k->file,r->proof_input,strlen(r->proof_input),
                  &k->tokens,&k->diag) ||
      !parse_source(&k->arena,k->file,ORIGIN_PROGRAM,&k->tokens,&k->decls,&k->diag))
    longjmp(*k->abort,1);
  if (before==k->decls.count)
    refuse(k,"MISSING_PROOF","no proof declaration");
  const Decl *d=k->decls.items+before;
  k->name=d->name;
  k->site=d->type;
  if (before+1!=k->decls.count || d->kind!=DECL_DEF || d->is_rec ||
      !d->type || strcmp(d->name,r->name))
    refuse(k,"PROPOSAL","expected exactly one typed def carryLaw");
  if (!same_syntax(reference.items[0].type,d->type))
    refuse(k,"STALE","proposed statement differs from the pinned declaration");
  k->proposal=d;
  k->file=file;
  k->site=NULL;
  k->name=NULL;
}
