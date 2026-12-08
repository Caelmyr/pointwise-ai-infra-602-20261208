# Routing receipts

A tree supplies one signed contribution selected by two splits. Missing values follow the export's direction at each visited split. The model bias and all selected leaf contributions define the exact score, which fits a signed 64-bit integer for every valid export.

The batch header sets the two decision thresholds. The routing queue can use automatic dispositions directly. Its review lane uses the exact integer to rank records. Audit flags independently require an exact score. Batch and row IDs are labels for receipts and may recur in one input. Receipts stay in input order, including across empty batches, even when policies change.

The workload generator models a mix of straight-through, audited, and review traffic. `--stats` measures model work at actual tree traversals within each batch. It is independent of wall-clock timing and reset with each batch.

Exports may repeat trees or carry trees whose four leaves are equal. At load time those are condensed: equal trees become one weighted tree and a constant-leaf tree folds into the bias. Each row then traverses only the distinct nonconstant trees, and `--stats` counts the traversals that actually happen.
