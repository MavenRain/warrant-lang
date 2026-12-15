source sum f609082fe32e7905f5337790bffa08c6b5b446d871a5b5ec76084c43c9a431a4
while sum 5 5
invariant sum bounds i n
invariant sum prefix acc i
writes sum i acc
ensures sum prefix acc n
variant sum gap n i
