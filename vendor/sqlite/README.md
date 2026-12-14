# SQLite 3.54.1

The [upstream amalgamation](https://www.sqlite.org/2026/sqlite-amalgamation-3540100.zip)
has SHA-256 `0a9c8e34352dad46006aa82836d5383bff9dc6bc9ce5a60553c05aa30e6ad1f9`.
Only sqlite3.c and sqlite3.h are used. Their hashes match the
[S1 measurement](../../probe/CAPABILITY.md#sqlite-under-tinycc).
The source ID is
`2026-10-16 14:45:20 555e07ef33f69a0957d24d8e555b702464a131d6f1607f4c3c1e4551e8e6ca76`.

These are unmodified [public domain](https://www.sqlite.org/copyright.html)
sources. The copyright disclaimer and blessing remain in each file.
The archive representation is gzip (-n -9) followed by standard
base64 with 76 columns per line. The build decodes both files and
checks [both digests](SHA256SUMS) before compilation. Use
`make check-sqlite` to check the expanded files again. The source
archives and this notice are part of the locked checker inputs.

Use TinyCC in C11 mode with the following SQLite settings.

```text
-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_DQS=0
-DSQLITE_DEFAULT_MEMSTATUS=0 -DSQLITE_DISABLE_INTRINSIC
```

This is a host dependency. It does not extend the C proof profile.
Keep all SQLite calls serialized within a process.
