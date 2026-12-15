/* The test driver and both target compilers share this input grid.
   The source traversal under test lives in the checker. */
static const uint64_t inputs[]={
  0,1,2,3,7,31,32,63,64,255,256,UINT32_MAX,UINT64_C(4294967296),
  UINT64_C(9223372036854775808),UINT64_MAX-1,UINT64_MAX
};
#define FIXED_CASES(X) \
  X(divide,divide,NULL) \
  X(divide,nl_div,NULL) \
  X(blocks,scoped,NULL) \
  X(blocks,early,NULL) \
  X(short,nl_mod,NULL) \
  X(short,both,NULL) \
  X(short,either,NULL) \
  X(short,shift,NULL) \
  X(compound,restricted,NULL) \
  X(compound,demorgan,NULL) \
  X(copied,copied,NULL) \
  X(positive,positive,NULL) \
  X(promotions,byte_div,NULL) \
  X(promotions,half_mod,NULL) \
  X(promotions,shift_low,NULL) \
  X(promotions,shift_word,NULL) \
  X(calls,wrapper,"test/m2/calls.spec") \
  X(calls,outer,"test/m2/calls.spec") \
  X(arguments,many,"test/m2/narrow.spec")
