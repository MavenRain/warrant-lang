source sum 7a633b515fa3eb29ef6b7b92f425e58620092dc3e8f23533220970ec6ccd453d
while sum 5 5
invariant sum bounds i n
invariant sum prefix acc i
writes sum i acc
ensures sum prefix acc n
variant sum gap n i
