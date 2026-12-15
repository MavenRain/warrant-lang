source sum e0819f04be3028db08b2672f73ed28308f767e3a47b6c47fb2063edf5f00426c
while sum 5 5
invariant sum bounds i n
invariant sum prefix acc i
writes sum i acc
ensures sum prefix acc n
variant sum gap n i
