source 4052d225758793f6fa36b4161fea3b63943ec6ecd8527279f6ae47addc60a90a
layout block 40 8 tag 0 words 8 8
requires sum_block atmost n 4
while sum_block 9 5
invariant sum_block prefix acc i b.words
writes sum_block i acc
variant sum_block gap n i
ensures sum_block sum b.words n
