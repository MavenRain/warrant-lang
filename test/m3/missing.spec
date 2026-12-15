source sum 2398edaa63f05e8e70c713f1caa8272987bea7a6e9d3bf011a8ac1b273275148
while sum 5 5
invariant sum bounds i n
invariant sum prefix acc i
writes sum i acc
ensures sum prefix acc n
variant sum gap n i
