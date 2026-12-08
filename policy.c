#include "gate.h"

Result finalized(const Batch *batch, const Row *row, int64_t score) {
    Decision decision = REVIEW;
    if (score < batch->reject_below) {
        decision = REJECT;
    } else if (score >= batch->release_at) {
        decision = RELEASE;
    }
    bool has_score = row->audit || decision == REVIEW;
    return (Result){decision, has_score, score};
}
