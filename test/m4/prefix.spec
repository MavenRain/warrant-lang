source 939dadc5d564a3e69831a91cfbe51cd1de3bbf9f441d732c4bd9ca449b468dc8
layout block 40 8 tag 0 words 8 8
requires sum_block atmost n 4
while sum_block 9 5
invariant sum_block prefix acc i b.words
writes sum_block i acc
variant sum_block gap n i
ensures sum_block sum b.words n
