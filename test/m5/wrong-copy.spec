source daac76ce0b413cbc6931ae7c7f6ddde7bf255dba469326af19c397cf115cb132
requires copy_words when-positive n shared src n initialized
requires copy_words when-positive n exclusive dst n
separate copy_words when-positive n dst src
while copy_words 5 5
invariant copy_words copied i dst src
writes copy_words i dst
variant copy_words gap n i
ensures copy_words original src to dst unchanged src frame
