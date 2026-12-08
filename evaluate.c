#include "gate.h"

Result evaluate(const Model *model, const Batch *batch, const Row *row,
                uint64_t *visits) {
    int64_t score = model->bias;
    for (size_t i = 0; i < model->count; ++i) {
        score += tree_score(&model->trees[i], row, visits);
    }
    return finalized(batch, row, score);
}
