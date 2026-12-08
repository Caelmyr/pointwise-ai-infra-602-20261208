# Margin Gate

Margin Gate runs an exported signed integer tree ensemble against local batches of feature rows. It emits an ordered routing report for an automated review queue. It builds with a C11 compiler and libc. The tests and workload use POSIX shell tools and Python 3's standard library.

```sh
make
make test
./margin-gate fixtures/reversal.model fixtures/reversal.batch --stats
python3 fixtures/make_load.py
./margin-gate fixtures/load.model fixtures/load.batch --stats > /tmp/margin-gate-report.txt
```

## Model and batch files

The input is whitespace-delimited ASCII. Integer tokens are decimal. Use `-` in place of the batch path to read the same protocol on standard input.

- Model starts with `model FEATURE_COUNT TREE_COUNT BIAS`. There are 1 to 64 features, 0 to 8192 trees and a signed bias in `[-2^55, 2^55]`.
- Each tree record has three `FEATURE_INDEX CUTOFF MISSING_LEFT` triples in root, left child, right child order, followed by four signed leaf values in left-left, left-right, right-left, right-right order. Feature indices start at zero. `MISSING_LEFT` is either 0 or 1. A present feature less than or equal to its signed cutoff goes left. For `?`, each split uses its own missing direction. Cutoffs, present features and leaves are signed 32-bit integers.
- Batch input starts with `batches BATCH_COUNT`. Each `batch ID REJECT_BELOW RELEASE_AT ROW_COUNT` header is followed by that many `ROW_ID AUDIT FEATURE...` records. Counts and row counts each support 0 to 1,000,000. IDs are nonnegative signed 64-bit integers and may recur. Audit is 0 or 1. The thresholds are signed 64-bit integers with `REJECT_BELOW < RELEASE_AT`.

The full signed score is the bias plus one leaf from each tree. Scores below `REJECT_BELOW` give `reject`. Scores at or above `RELEASE_AT` give `release`. All other scores give `review`. Each batch report starts with `batch ID`. It contains one `ROW_ID STATUS SCORE` line per row, in input order. Every audited row and every `review` row carry the exact complete score. Other rows have `-` in the score column. Review staff use the reported score for ranking. With `--stats`, stderr adds `batch ID rows N visits N` for each complete batch. A visit counts an actual tree traversal for one row. The count starts at zero for every batch.

Malformed input exits 2. For batch input, output emitted for earlier records stays available. A reader requiring an entirely valid submission must also check the exit code.
