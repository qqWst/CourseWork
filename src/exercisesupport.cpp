#include "exercisesupport.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

namespace {

const vector<ExerciseLevel> euclidLevels = {
    {"Новичок", "A и B от 2 до 50"},
    {"Ученик", "A и B от 2 до 500"},
    {"Средний", "A и B от 2 до 5 000"},
    {"Опытный", "A и B от 2 до 50 000"},
    {"Сложный", "A и B от 2 до 1 000 000"},
};

const vector<ExerciseLevel> inverseLevels = {
    {"Новичок", "модуль N от 11 до 50"},
    {"Ученик", "модуль N от 51 до 200"},
    {"Средний", "модуль N от 201 до 1 000"},
    {"Опытный", "модуль N от 1 001 до 5 000"},
    {"Сложный", "модуль N от 5 001 до 100 000"},
};

const vector<ExerciseLevel> powerLevels = {
    {"Новичок", "N от 11 до 30, показатель 2–8"},
    {"Ученик", "N от 31 до 100, показатель 9–16"},
    {"Средний", "N от 101 до 500, показатель 17–32"},
    {"Опытный", "N от 501 до 2 000, показатель 33–64"},
    {"Сложный", "N от 2 001 до 10 000, показатель 65–128"},
};

const vector<ExerciseLevel> totientLevels = {
    {"Новичок", "N — одно простое число до 97"},
    {"Ученик", "N — два простых множителя до 19"},
    {"Средний", "N — два простых множителя до 97"},
    {"Опытный", "N — три простых множителя до 37"},
    {"Сложный", "N — четыре простых множителя до 97"},
};

const vector<ExerciseLevel> fractionLevels = {
    {"Новичок", "4 коэффициента, значения до 5"},
    {"Ученик", "5 коэффициентов, значения до 7"},
    {"Средний", "6 коэффициентов, значения до 9"},
    {"Опытный", "7 коэффициентов, значения до 11"},
    {"Сложный", "8 коэффициентов, значения до 13"},
};

bool readNumber(const ExerciseData &data, const string &key, int64_t &value) {
    const auto found = data.find(key);
    if (found == data.end()) {
        return false;
    }
    try {
        value = stoll(found->second);
    } catch (const exception &) {
        return false;
    }
    return true;
}

bool parseCoefficients(const string &text, vector<int64_t> &coefficients) {
    coefficients.clear();
    string token;
    stringstream input(text);
    while (getline(input, token, ',')) {
        int64_t value = 0;
        try {
            value = stoll(token);
        } catch (const exception &) {
            return false;
        }
        if (value < 1 || value > 20) {
            return false;
        }
        coefficients.push_back(value);
    }
    return coefficients.size() >= 3 && coefficients.size() <= 8;
}

int levelFromBound(int64_t value, const vector<int64_t> &maximums) {
    for (size_t index = 0; index < maximums.size(); ++index) {
        if (value <= maximums.at(index)) {
            return static_cast<int>(index) + 1;
        }
    }
    return static_cast<int>(maximums.size());
}

int euclidLevel(const ExerciseData &data) {
    int64_t a = 0;
    int64_t b = 0;
    if (!readNumber(data, "a", a) || !readNumber(data, "b", b)) {
        return 0;
    }
    if (a < 2 || b < 2) {
        return 0;
    }
    return levelFromBound(max(a, b), {50, 500, 5000, 50000, 1000000});
}

int inverseLevel(const ExerciseData &data)
{
    int64_t a = 0;
    int64_t n = 0;
    if (!readNumber(data, "a", a) || !readNumber(data, "n", n)) {
        return 0;
    }
    if (a < 1 || n < 11) {
        return 0;
    }
    return levelFromBound(n, {50, 200, 1000, 5000, 100000});
}

int powerLevel(const ExerciseData &data) {
    int64_t b = 0;
    int64_t n = 0;
    if (!readNumber(data, "b", b) || !readNumber(data, "n", n)) {
        return 0;
    }
    if (b < 2 || n < 11) {
        return 0;
    }
    const int byModulus = levelFromBound(n, {30, 100, 500, 2'000, 10'000});
    const int byExponent = levelFromBound(b, {8, 16, 32, 64, 128});
    return max(byModulus, byExponent);
}


int totientLevel(const ExerciseData &data) {
    int64_t n = 0;
    if (!readNumber(data, "n", n) || n < 2) {
        return 0;
    }
    int64_t remaining = n;
    int64_t largestPrime = 1;
    int distinctPrimes = 0;
    for (int64_t prime = 2; prime <= remaining / prime; ++prime) {
        if (remaining % prime != 0) {
            continue;
        }
        ++distinctPrimes;
        largestPrime = max(largestPrime, prime);
        while (remaining % prime == 0) {
            remaining /= prime;
        }
    }
    if (remaining > 1) {
        ++distinctPrimes;
        largestPrime = max(largestPrime, remaining);
    }
    if (distinctPrimes <= 1) {
        return 1;
    }
    if (distinctPrimes == 2) {
        return largestPrime <= 19 ? 2 : 3;
    }
    return distinctPrimes == 3 ? 4 : 5;
}

int fractionLevel(const ExerciseData &data) {
    const auto found = data.find("coefficients");
    vector<int64_t> coefficients;
    if (found == data.end() || !parseCoefficients(found->second, coefficients)) {
        return 0;
    }
    const int byCount = levelFromBound(static_cast<int64_t>(coefficients.size()),
                                       {4, 5, 6, 7, 8});
    const int64_t maximum = *max_element(coefficients.begin(), coefficients.end());
    const int byValue = levelFromBound(maximum, {5, 7, 9, 11, 13});
    return max(byCount, byValue);
}

}  // namespace

namespace ExerciseSupport {

vector<ExerciseLevel> levels(ExerciseKind kind) {
    switch (kind) {
    case ExerciseKind::Euclid:
        return euclidLevels;
    case ExerciseKind::ModularInverse:
        return inverseLevels;
    case ExerciseKind::ModularPower:
        return powerLevels;
    case ExerciseKind::EulerTotient:
        return totientLevels;
    case ExerciseKind::ContinuedFraction:
        return fractionLevels;
    }
    return {};
}

int levelFor(ExerciseKind kind, const ExerciseData &data) {
    switch (kind) {
    case ExerciseKind::Euclid:
        return euclidLevel(data);
    case ExerciseKind::ModularInverse:
        return inverseLevel(data);
    case ExerciseKind::ModularPower:
        return powerLevel(data);
    case ExerciseKind::EulerTotient:
        return totientLevel(data);
    case ExerciseKind::ContinuedFraction:
        return fractionLevel(data);
    }
    return 0;
}

}  // namespace ExerciseSupport