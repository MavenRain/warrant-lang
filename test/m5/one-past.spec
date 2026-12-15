source 9ab5e36d5b9a250f3b3ee8151310d6d6ed807ff52da84c7eee85bd63ebb127fc
requires sum_words when-positive n shared xs n initialized
while sum_words 4 5
invariant sum_words prefix acc i xs
writes sum_words i acc
variant sum_words gap n i
ensures sum_words sum xs n unchanged heap
