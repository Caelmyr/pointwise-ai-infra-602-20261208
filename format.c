#include "gate.h"

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

/* Consume a whole whitespace-delimited token, including an overlong one. */
static bool token(FILE *file, char buffer[32]) {
    int ch;
    do {
        ch = fgetc(file);
    } while (ch != EOF && isspace(ch));
    size_t length = 0;
    while (ch != EOF && !isspace(ch)) {
        if (length < 31) {
            buffer[length] = (char)ch;
        }
        ++length;
        ch = fgetc(file);
    }
    if (!length || length >= 32 || memchr(buffer, '\0', length)) {
        return false;
    }
    buffer[length] = '\0';
    return true;
}

static bool parse_number(const char *text, int64_t minimum, int64_t maximum,
                         int64_t *value) {
    char *end;
    errno = 0;
    long long parsed = strtoll(text, &end, 10);
    if (errno || end == text || *end || parsed < minimum || parsed > maximum) {
        return false;
    }
    *value = (int64_t)parsed;
    return true;
}

bool word(FILE *file, const char *expected) {
    char text[32];
    return token(file, text) && strcmp(expected, text) == 0;
}

bool number(FILE *file, int64_t minimum, int64_t maximum, int64_t *value) {
    char text[32];
    return token(file, text) && parse_number(text, minimum, maximum, value);
}

bool at_end(FILE *file) {
    int ch;
    do {
        ch = fgetc(file);
    } while (ch != EOF && isspace(ch));
    return ch == EOF && !ferror(file);
}

static bool read_tree(FILE *file, size_t features, Tree *tree) {
    for (size_t i = 0; i < 3; ++i) {
        int64_t feature, cutoff, missing_left;
        if (!number(file, 0, (int64_t)features - 1, &feature) ||
            !number(file, INT32_MIN, INT32_MAX, &cutoff) ||
            !number(file, 0, 1, &missing_left)) {
            return false;
        }
        tree->splits[i] = (Split){(size_t)feature, (int32_t)cutoff, missing_left != 0};
    }
    for (size_t i = 0; i < 4; ++i) {
        int64_t leaf;
        if (!number(file, INT32_MIN, INT32_MAX, &leaf)) {
            return false;
        }
        tree->leaves[i] = (int32_t)leaf;
    }
    tree->weight = 1;
    return true;
}

/* Every field in the same order for both equality and sorting. */
static int compare_trees(const void *left, const void *right) {
    const Tree *a = left, *b = right;
    for (size_t i = 0; i < 3; ++i) {
        if (a->splits[i].feature != b->splits[i].feature) {
            return a->splits[i].feature < b->splits[i].feature ? -1 : 1;
        }
        if (a->splits[i].cutoff != b->splits[i].cutoff) {
            return a->splits[i].cutoff < b->splits[i].cutoff ? -1 : 1;
        }
        if (a->splits[i].missing_left != b->splits[i].missing_left) {
            return a->splits[i].missing_left ? 1 : -1;
        }
    }
    for (size_t i = 0; i < 4; ++i) {
        if (a->leaves[i] != b->leaves[i]) {
            return a->leaves[i] < b->leaves[i] ? -1 : 1;
        }
    }
    return 0;
}

static bool same_tree(const Tree *a, const Tree *b) {
    return compare_trees(a, b) == 0;
}

static bool constant_tree(const Tree *tree) {
    return tree->leaves[1] == tree->leaves[0] &&
           tree->leaves[2] == tree->leaves[0] &&
           tree->leaves[3] == tree->leaves[0];
}

/* Fold equal trees into one weighted tree and constant leaves into the bias. */
static void condense(Model *model) {
    if (model->count > 1) {
        qsort(model->trees, model->count, sizeof(*model->trees), compare_trees);
    }
    size_t kept = 0;
    for (size_t i = 0; i < model->count;) {
        size_t end = i + 1;
        while (end < model->count && same_tree(&model->trees[i], &model->trees[end])) {
            ++end;
        }
        uint32_t weight = (uint32_t)(end - i);
        if (constant_tree(&model->trees[i])) {
            model->bias += (int64_t)model->trees[i].leaves[0] * (int64_t)weight;
        } else {
            model->trees[kept] = model->trees[i];
            model->trees[kept].weight = weight;
            ++kept;
        }
        i = end;
    }
    model->count = kept;
}

bool read_model(FILE *file, Model *model) {
    int64_t features, count, bias;
    if (!word(file, "model") || !number(file, 1, MAX_FEATURES, &features) ||
        !number(file, 0, MAX_TREES, &count) ||
        !number(file, -(INT64_C(1) << 55), INT64_C(1) << 55, &bias)) {
        return false;
    }
    Tree *trees = count ? calloc((size_t)count, sizeof(*trees)) : NULL;
    if (count && !trees) {
        return false;
    }
    *model = (Model){(size_t)features, (size_t)count, bias, trees};
    for (size_t i = 0; i < model->count; ++i) {
        if (!read_tree(file, model->features, &model->trees[i])) {
            return false;
        }
    }
    condense(model);
    return at_end(file);
}

bool read_batch(FILE *file, Batch *batch) {
    int64_t count;
    if (!word(file, "batch") || !number(file, 0, INT64_MAX, &batch->id) ||
        !number(file, INT64_MIN, INT64_MAX, &batch->reject_below) ||
        !number(file, INT64_MIN, INT64_MAX, &batch->release_at) ||
        !number(file, 0, MAX_ROWS, &count) || batch->reject_below >= batch->release_at) {
        return false;
    }
    batch->count = (size_t)count;
    return true;
}

bool read_row(FILE *file, size_t features, Row *row) {
    int64_t audit;
    if (!number(file, 0, INT64_MAX, &row->id) || !number(file, 0, 1, &audit)) {
        return false;
    }
    row->audit = audit != 0;
    for (size_t i = 0; i < features; ++i) {
        char text[32];
        if (!token(file, text)) {
            return false;
        }
        if (!strcmp(text, "?")) {
            row->values[i] = MISSING;
        } else if (!parse_number(text, INT32_MIN, INT32_MAX, &row->values[i])) {
            return false;
        }
    }
    return true;
}
