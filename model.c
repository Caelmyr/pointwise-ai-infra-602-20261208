#include "gate.h"

#include <stdlib.h>

static bool went_right(const Split *split, const Row *row) {
    int64_t value = row->values[split->feature];
    return value == MISSING ? !split->missing_left : value > split->cutoff;
}

int32_t tree_score(const Tree *tree, const Row *row, uint64_t *visits) {
    ++*visits;
    size_t side = went_right(&tree->splits[0], row);
    size_t branch = went_right(&tree->splits[1 + side], row);
    return tree->leaves[2 * side + branch];
}

void free_model(Model *model) {
    free(model->trees);
}
