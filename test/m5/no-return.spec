source 3d57a96774fc1b7c9cc8cd0ba57999d40da89d6b81f0d10c5d7859a7a6bf0f2f
requires copy_words when-positive n shared src n initialized
requires copy_words when-positive n exclusive dst n
separate copy_words when-positive n dst src
while copy_words 4 5
invariant copy_words copied i dst src
writes copy_words i dst
variant copy_words gap n i
ensures copy_words original src to dst unchanged src frame
