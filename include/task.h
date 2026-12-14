#pragma once

#include "cryptomath.h"

#include <QString>
#include <optional>

struct User {
    qint64 id = 0;
    QString username;
};

struct TaskRecord {
    qint64 id = 0;
    QString title;
    CryptoMath::Algorithm algorithm = CryptoMath::Algorithm::Euclid;
    qint64 a = 0;
    qint64 b = 0;
    qint64 n = 0;
    qint64 expectedResult = 0;
    bool solved = false;
};

enum class TaskSortField {
    Id,
    Title,
    Algorithm,
    OperandA,
    OperandB,
    Modulus,
    ExpectedResult,
    Status
};

struct TaskFilter {
    std::optional<qint64> id;
    std::optional<CryptoMath::Algorithm> algorithm;
    std::optional<bool> solved;
    TaskSortField sortField = TaskSortField::Id;
    bool ascending = true;
};

struct TaskStatistics {
    qint64 totalTasks = 0;
    qint64 solvedTasks = 0;
    qint64 attempts = 0;
};

inline CryptoMath::Input mathInput(const TaskRecord &task)
{
    return {task.algorithm, task.a, task.b, task.n};
}
