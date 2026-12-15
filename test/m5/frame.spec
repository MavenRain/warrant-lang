source 27d811b035354f894f62c563c29a9dfa049f79ef04792a42c9f835aa7ad0e060
requires sum_words when-positive n shared xs n initialized
while sum_words 4 5
invariant sum_words prefix acc i xs
writes sum_words i acc xs
variant sum_words gap n i
ensures sum_words sum xs n unchanged heap
