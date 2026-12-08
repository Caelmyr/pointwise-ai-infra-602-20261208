#!/bin/sh
set -eu
output=$(mktemp -d)
trap 'rm -rf "$output"' EXIT
./margin-gate fixtures/reversal.model fixtures/reversal.batch --stats > "$output/report" 2> "$output/stats"
diff -u fixtures/reversal.expected "$output/report"
./margin-gate fixtures/reversal.model - < fixtures/reversal.batch > "$output/stream"
diff -u fixtures/reversal.expected "$output/stream"
grep -qx 'batch 8 rows 0 visits 0' "$output/stats"
printf 'model 1 0 2147483648\n' > "$output/model"
printf 'batches 1\nbatch 1 -900 2147483648 1\n9 1 -2147483648\n' > "$output/input"
printf 'batch 1\n9 release 2147483648\n' > "$output/expected"
./margin-gate "$output/model" "$output/input" > "$output/report"
diff -u "$output/expected" "$output/report"
printf 'batches 1\nbatch 1 0 0 0\n' > "$output/bad"
if ./margin-gate "$output/model" "$output/bad" > "$output/report" 2> "$output/error"; then
    exit 1
else
    test "$?" -eq 2
fi
grep -qx 'invalid batch input' "$output/error"
