#pragma once

#include <cstddef>
#include <vector>

using namespace std;

namespace AssessmentVariantSelection {

inline size_t nextVariantIndex(const vector<int> &assignmentCounts)
{
    if (assignmentCounts.empty()) {
        return 0;
    }

    size_t bestIndex = 0;
    for (size_t index = 1; index < assignmentCounts.size(); ++index) {
        if (assignmentCounts[index] < assignmentCounts[bestIndex]) {
            bestIndex = index;
        }
    }
    return bestIndex;
}

}
