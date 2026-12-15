source 5c4c9cbe3f45bf1add1aef548cf766550dddc65e2aa49c638e0c32bff721cf6d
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
