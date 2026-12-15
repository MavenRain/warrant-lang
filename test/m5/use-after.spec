source 6c07e5bf7056e83076de8ada5f0342401dfaa9dc026fee716d4fb5028e0e140b
requires copy_words when-positive n shared src n initialized
requires copy_words when-positive n exclusive dst n
separate copy_words when-positive n dst src
while copy_words 5 5
invariant copy_words copied i dst src
writes copy_words i dst
variant copy_words gap n i
ensures copy_words original src to dst unchanged src frame
allocator reserve_words bytes null-or-fresh aligned 8 raw
release release_words live exclusive base
requires copy_client when-allocated n shared src n initialized
ensures copy_client unchanged src frame no-escape leak-free
