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

# Repeated and constant-leaf trees must fold into exact scores.
# T1 (feature 0, cutoff 0, missing right): leaves 3; T3 is identical (weight 2).
# T2 (feature 1, cutoff 0): leaves 1 everywhere, so it folds into the bias.
# T4 (feature 0 left / feature 2 right): leaves 2 -8 2 -8.
# Bias 5 plus the folded T2 contribution of 1 gives an effective bias of 6.
# Row "1 ? 1" -> 6 + 2*3 + (-8) = 4; row "0 1 0" -> 6 + 2*3 + 1 + 2 = 14.
cat > "$output/model2" <<'EOF'
model 3 4 5
0 0 1 0 0 0 0 0 0 3 3 3 3
1 0 0 0 0 0 0 0 0 1 1 1 1
0 0 1 0 0 0 0 0 0 3 3 3 3
0 0 0 0 0 0 2 0 0 2 -8 2 -8
EOF
cat > "$output/batch2" <<'EOF'
batches 4
batch 1 4 14 2
7 0 1 ? 1
8 1 0 1 0
batch 1 -100 4 0
batch 1 5 100 1
9 0 0 ? 0
batch 1 4 14 1
8 0 0 1 0
EOF
cat > "$output/expected2" <<'EOF'
batch 1
7 review 4
8 release 14
batch 1
batch 1
9 review 14
batch 1
8 release -
EOF
./margin-gate "$output/model2" "$output/batch2" > "$output/report2"
diff -u "$output/expected2" "$output/report2"
