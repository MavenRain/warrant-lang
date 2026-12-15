source 7b434564578ae237810693066ef63132c550957d1ffb2dfaef0bc0e04ab33bda
requires sum_words when-positive n shared xs n initialized
while sum_words 4 5
invariant sum_words prefix acc i xs
writes sum_words i acc
variant sum_words gap n i
ensures sum_words sum xs n unchanged heap
