source 6fcd2d47c7f60bb2222f4ce6992769e875f951237b77ed1be7b7cfba1b42bbd4
layout block 40 8 tag 0 words 8 8
requires sum_block atmost n 4
while sum_block 9 5
invariant sum_block prefix acc i b.words
writes sum_block i acc
variant sum_block gap n i
ensures sum_block sum b.words n
