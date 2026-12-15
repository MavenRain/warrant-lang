source sum 832cdf83ae6178d199eae6520cc04815ad1e1dedd0c7e156c637abcac927cc77
while sum 5 5
invariant sum bounds i n
invariant sum prefix acc i
writes sum i acc
ensures sum prefix acc n
variant sum gap n i
