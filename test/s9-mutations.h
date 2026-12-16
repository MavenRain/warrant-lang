/* Offsets refer to the pinned test/s9/entry.lang module. Verify both
   the original byte and the new module's independent WABT verdict.
   Never instantiate a mutation, even the one with a trapping start. */
static void valid_mutation(size_t n) {
  save(temporary,bytes,n);
  command(0,(const char *const[]){"/usr/bin/env","wasm-validate",temporary,NULL});
  bad_file(1,"ENTRY_MODULE");
}

static void insert(size_t *size, size_t at, const unsigned char *extra, size_t count) {
  CHECK(at<=*size && count<sizeof bytes-*size);
  memmove(bytes+at+count,bytes+at,*size-at);
  memcpy(bytes+at,extra,count);
  *size+=count;
}

static void module_changes(void) {
  size_t n=load(MOD,bytes,sizeof bytes);
  CHECK(n==0x215 && bytes[0x5b]==3 && bytes[0x6b]==7 && bytes[0x123]==10);
  /* Name, function index, function type, immediate, comparison,
     local and call target. Some of these leave the signature intact. */
  const struct { unsigned offset,was,now; } edits[]={
    {0x70,'s','f'},{0x7b,0,1},{0x5e,0,1},{0x12c,1,0},
    {0x133,0x51,0x58},{0x130,0,1},{0x17a,1,0}
  };
  for (size_t i=0;i<SIZE(edits);i++) {
    size_t at=edits[i].offset;
    CHECK((unsigned char)bytes[at]==edits[i].was);
    bytes[at]=(char)edits[i].now;
    valid_mutation(n);
    bytes[at]=(char)edits[i].was;
  }
  const char *why="ENTRY_MODULE";
  mutation(1,n,0x7a,1,why);    /* wrong export kind */
  mutation(1,n,0x7b,127,why);  /* index beyond the vector */
  mutation(1,n,0x12a,1,why);   /* scratch i32 instead of i64 */
  mutation(1,n,0x130,99,why);  /* absent local */
  mutation(1,n,0x133,0x51,why); /* unreachable */
  mutation(1,n,0x1c3,1,why);   /* tenth byte has extra significant bits */
  mutation(1,n,0x1d3,128,why); /* signed continuation after bit 64 */
  mutation(1,n,0x123,2,why);   /* start in the code position */

  /* A memory import. No defined function index changes. */
  const unsigned char import[]={2,8,1,1,'m',1,'x',2,0,1};
  insert(&n,0x5b,import,sizeof import);
  valid_mutation(n);

  /* Insert an implicit start for an additional [] -> [] body. */
  n=load(MOD,bytes,sizeof bytes);
  const unsigned char trap[]={3,0,0,11},start[]={8,1,13},index[]={13},type[]={0x60,0,0};
  bytes[0x124]=(char)0xf3;
  bytes[0x126]++;
  insert(&n,n,trap,sizeof trap);
  insert(&n,0x123,start,sizeof start);
  bytes[0x5c]++;
  bytes[0x5d]++;
  insert(&n,0x6b,index,sizeof index);
  bytes[9]+=3;
  bytes[10]++;
  insert(&n,0x5b,type,sizeof type);
  valid_mutation(n);

  /* Wasm permits padding here. The checked encoding is unique. */
  n=load(MOD,bytes,sizeof bytes);
  const unsigned char pad[]={0};
  bytes[9]=(char)0xd1;
  insert(&n,10,pad,1);
  valid_mutation(n);
  n=load(MOD,bytes,sizeof bytes);
  bytes[0x124]=(char)0xf0;
  bytes[0x127]++;
  bytes[0x12c]=(char)0x81;
  insert(&n,0x12d,pad,1);
  valid_mutation(n);

  /* A valid but undeclared custom section and an oversized artifact. */
  n=load(MOD,bytes,sizeof bytes);
  const unsigned char custom[]={0,2,1,'z'};
  insert(&n,n,custom,sizeof custom);
  valid_mutation(n);
  /* Reach the file cap with a valid, unrequested custom section.
     Then cross it by one byte. */
  n=load(MOD,bytes,sizeof bytes);
  unsigned payload=(unsigned)(1048576-n-4);
  bytes[n++]=0;
  bytes[n++]=(char)(128|(payload&127));
  bytes[n++]=(char)(128|((payload>>7)&127));
  bytes[n++]=(char)(payload>>14);
  bytes[n++]=1;
  bytes[n++]='z';
  memset(bytes+n,0,1048577-n);
  valid_mutation(1048576);
  save(temporary,bytes,1048577);
  bad_file(1,why);
}

static void wire_changes(void) {
  size_t n=load(RESULT,bytes,sizeof bytes);
  CHECK(n==55);
  for (size_t i=46;i<n;i++) mutation(3,n,i,1,"ENTRY_OUTPUT");
  CLI(0,"pack",FILE9,NAME,"bb:s","-o",temporary,"1","1");
  bad_file(2,"ENTRY_INPUT");
  CLI(0,"pack",ID,"-o",temporary,"0","0");
  CLI(0,RUN(MAN,MOD,temporary));
  wire_result(temporary,"SUCCESS 1\n");
  CLI(0,"unpack",ID,temporary);
  CHECK(!strcmp(out,"SUCCESS 1\n"));
  REJECT("ENTRY_OUTPUT","unpack",FILE9,NAME,"bb:s",temporary);
  REJECT("ENTRY_EXPORT","launch",FILE9,"absent",FORMAT,
         "--expect",MAN,"--module",MOD,"--input",IN);
  REJECT("ENTRY_INPUT",RUN(MAN,MOD,dir));
  REJECT("ENTRY_MANIFEST",RUN(IN,MOD,IN));
  REJECT("ENTRY_MODULE",RUN(MAN,MAN,IN));
  REJECT("INPUT",GOOD,"--memory","18446744073709551616");
}
