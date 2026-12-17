# A four-task comparison

Measure the anonymous function between two tab separators in
[functions.tsv](functions.tsv), or between a tab and LF in the final
column. Exclude separators, the task name, type signature of the entry,
call site and driver. Count every space, type annotation and punctuation
mark inside the function. The Warrant and Rust inputs have explicit
parameter types. The Python inputs are expressions for the standard
interpreter. All three receive the same unsigned 64-bit words.

| Task | Warrant | Python | Rust |
|---|---:|---:|---:|
| Subtract b from a with a floor of zero | 16 | 13 | 18 |
| Return the larger word | 28 | 10 | 15 |
| Return the absolute difference | 38 | 10 | 16 |
| Limit each word to 100 before addition | 38 | 18 | 22 |
| **Total tokens** | **120** | **51** | **71** |

Each function must return all twelve [expected answers](vectors.tsv)
in order. The vectors include ties, reversed inputs, both sides of 100
and the largest word. The [result table](results.tsv) gives byte counts,
token counts, retries, correct results and every token ID. A retry is a
change to a measured function after a failed trial. No function changed.
The first Warrant driver tried an inferred entry signature. It checked
but scalar evaluation refused it with `REFUSE_LOWER`. The client
reproduces that failure, then supplies `Nat -> Nat -> Nat` for every
Warrant entry. That is one driver correction, separate from the retries
in the table. No time or model sampling claim follows from these results.

These 144 checks cover the listed examples only. The small word tasks
favor built-ins such as `abs_diff` and `max`. The study measures neither
proof size nor general language efficiency. It has no role in checking
a warrant. Never run this driver on user-supplied expressions.

## Reproduce

Use the [pinned host](../PIN), Python 3.15.2 for evaluation and
`rustc 1.96.0-nightly (cf7da0b72 2026-03-30)` with edition 2021 and
overflow checks enabled. The tokenizer uses CPython 3.13.2, ttok 0.3
and tiktoken 0.12.0. The local model key `gpt-4` selects
[`cl100k_base`](https://github.com/openai/tiktoken/blob/0.12.0/tiktoken/model.py).
No model is called. The
[encoding definition](https://github.com/openai/tiktoken/blob/0.12.0/tiktoken_ext/openai_public.py)
pins the vocabulary by SHA-256. The client checks that hash before
launching the tokenizer.

Run these one-time dependency commands from the root of a trusted
checkout. They fetch tools and vocabulary only. An existing matching
environment and cache can be reused.

```text
make build
uv --no-cache venv --python 3.13 build/study-tools
uv --no-cache pip install --only-binary :all: --python build/study-tools/bin/python ttok==0.3 tiktoken==0.12.0
mkdir -p build/study-cache
curl -fLsS https://openaipublic.blob.core.windows.net/encodings/cl100k_base.tiktoken -o build/study-cache/9b5ad71b2ce5302211f9c61530b329a4922fc6a4
```

Run the measurement offline.

```text
env TIKTOKEN_CACHE_DIR=build/study-cache TTOK=build/study-tools/bin/ttok make check-study
```

The [C client](client.c) invokes each local tool directly. Warrant
checks the canonical declarations before evaluation. The Python REPL
displays each application. Rust builds a fresh client from the trusted
closures. The client compares all three streams byte for byte with
`build/study/expected`. It runs ttok in encode and decode modes, verifies
every round trip and writes `build/study/results.tsv`. The target
compares this file with the pinned table. Keep all generated files under
`build/`. The normal `make check` never runs the measurement.
