# Margin Gate design

The model is loaded once per invocation. Batch headers carry their own decision policy, and rows are read in order with a reusable stack buffer. The CLI emits routing receipts as rows are processed.

- `format.c` validates the wire format, interprets missing features and loads the immutable export.
- `model.c` walks a depth-two tree and tracks work at the tree evaluation boundary.
- `evaluate.c` combines signed contributions for an individual inference.
- `policy.c` decides routing and whether an exact score is part of the receipt.
- `gate.c` handles file lifetimes, batch boundaries, output order and performance counters.

`fixtures/reversal.*` exercises the same CLI path used for an operating batch. `fixtures/make_load.py` builds a larger deterministic model and four populated batches plus an empty batch.
