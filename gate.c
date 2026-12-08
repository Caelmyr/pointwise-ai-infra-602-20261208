#include "gate.h"

#include <inttypes.h>
#include <string.h>

static const char *decision_name(Decision decision) {
    static const char *const names[] = {"reject", "review", "release"};
    return names[decision];
}

static bool process(FILE *file, const Model *model, bool stats) {
    int64_t count;
    if (!word(file, "batches") || !number(file, 0, MAX_ROWS, &count)) {
        return false;
    }
    for (int64_t i = 0; i < count; ++i) {
        Batch batch;
        if (!read_batch(file, &batch)) {
            return false;
        }
        uint64_t visits = 0;
        printf("batch %" PRId64 "\n", batch.id);
        for (size_t j = 0; j < batch.count; ++j) {
            Row row;
            if (!read_row(file, model->features, &row)) {
                return false;
            }
            Result result = evaluate(model, &batch, &row, &visits);
            printf("%" PRId64 " %s", row.id, decision_name(result.decision));
            if (result.has_score) {
                printf(" %" PRId64 "\n", result.score);
            } else {
                puts(" -");
            }
        }
        if (stats) {
            fprintf(stderr, "batch %" PRId64 " rows %zu visits %" PRIu64 "\n",
                    batch.id, batch.count, visits);
        }
    }
    return at_end(file);
}

static int fail(const char *message) {
    fprintf(stderr, "%s\n", message);
    return 2;
}

int main(int argc, char **argv) {
    if (argc < 3 || argc > 4 || (argc == 4 && strcmp(argv[3], "--stats"))) {
        return fail("usage: margin-gate MODEL BATCHES [--stats]");
    }
    FILE *model_file = fopen(argv[1], "rb");
    if (!model_file) {
        return fail("cannot open model");
    }
    Model model = {0};
    bool loaded = read_model(model_file, &model);
    fclose(model_file);
    if (!loaded) {
        free_model(&model);
        return fail("invalid model");
    }
    FILE *input = strcmp(argv[2], "-") ? fopen(argv[2], "rb") : stdin;
    if (!input) {
        free_model(&model);
        return fail("cannot open batch input");
    }
    bool ok = process(input, &model, argc == 4);
    if (input != stdin) {
        fclose(input);
    }
    free_model(&model);
    if (!ok) {
        return fail("invalid batch input");
    }
    return fflush(stdout) == EOF || ferror(stdout) ? fail("cannot write report") : 0;
}
