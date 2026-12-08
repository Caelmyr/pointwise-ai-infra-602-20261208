#include "gate.h"

Result evaluate(const Model *model, const Batch *batch, const Row *row,
                uint64_t *visits) {
    int64_t score = model->bias;
    for (size_t i = 0; i < model->count; ++i) {
        const Tree *tree = &model->trees[i];
        score += (int64_t)tree_score(tree, row, visits) * (int64_t)tree->weight;
    }
    return finalized(batch, row, score);
}
