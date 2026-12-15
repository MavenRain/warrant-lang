source sum 8219b5bae9722b5b3235b93f4d38938973dfacdd78bea6c58ff964c17ea24b29
while sum 5 5
invariant sum bounds i n
invariant sum prefix acc i
writes sum i acc
ensures sum prefix acc n
variant sum gap n i
