#ifndef MARGIN_GATE_H
#define MARGIN_GATE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define MAX_FEATURES 64
#define MAX_TREES 8192
#define MAX_ROWS 1000000
#define MISSING INT64_MIN

typedef struct {
    size_t feature;
    int32_t cutoff;
    bool missing_left;
} Split;

typedef struct {
    Split splits[3];
    int32_t leaves[4];
    uint32_t weight;
} Tree;

typedef struct {
    size_t features;
    size_t count;
    int64_t bias;
    Tree *trees;
} Model;

typedef struct {
    int64_t id;
    int64_t reject_below;
    int64_t release_at;
    size_t count;
} Batch;

typedef struct {
    int64_t id;
    bool audit;
    int64_t values[MAX_FEATURES];
} Row;

typedef enum { REJECT, REVIEW, RELEASE } Decision;

typedef struct {
    Decision decision;
    bool has_score;
    int64_t score;
} Result;

bool word(FILE *file, const char *expected);
bool number(FILE *file, int64_t minimum, int64_t maximum, int64_t *value);
bool at_end(FILE *file);
bool read_model(FILE *file, Model *model);
bool read_batch(FILE *file, Batch *batch);
bool read_row(FILE *file, size_t features, Row *row);
void free_model(Model *model);
int32_t tree_score(const Tree *tree, const Row *row, uint64_t *visits);
Result finalized(const Batch *batch, const Row *row, int64_t score);
Result evaluate(const Model *model, const Batch *batch, const Row *row,
                uint64_t *visits);

#endif
