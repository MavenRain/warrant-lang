source 110450e0b9998478da67fc740d2a076800616ff28b6487e97e6376259786a090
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
