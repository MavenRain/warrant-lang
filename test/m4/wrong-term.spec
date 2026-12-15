source d8efa5cc117ca53ad519b95a9493b6de7f800d9d852f5151055cc3860fd64e79
layout block 40 8 tag 0 words 8 8
requires sum_block atmost n 4
while sum_block 9 5
invariant sum_block prefix acc i b.words
writes sum_block i acc
variant sum_block gap n i
ensures sum_block sum b.words n
