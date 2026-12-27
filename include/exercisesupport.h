#pragma once

#include "exercise.h"

#include <string>
#include <vector>

using namespace std;

struct ExerciseLevel {
    string title;
    string hint;
};

namespace ExerciseSupport {

vector<ExerciseLevel> levels(ExerciseKind kind);

int levelFor(ExerciseKind kind, const ExerciseData &data);

}