source sum 451f3fa9d2d3aca6f7755b1a18fca3f2c8e4ed2cb6977ba2080f544ea7c7e2c5
while sum 5 5
invariant sum bounds i n
invariant sum prefix acc i
writes sum i acc
ensures sum prefix acc n
variant sum gap n i
