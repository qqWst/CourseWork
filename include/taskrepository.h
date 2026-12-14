#pragma once

#include "task.h"

#include <QString>
#include <vector>

class TaskRepository final {
public:
    std::vector<TaskRecord> listForUser(qint64 userId, const TaskFilter &filter,
                                        QString &error) const;
    bool create(qint64 userId, TaskRecord &task, QString &error) const;
    bool update(qint64 userId, TaskRecord &task, QString &error) const;
    bool remove(qint64 userId, qint64 taskId, QString &error) const;
    bool recordAttempt(qint64 userId, qint64 taskId, qint64 submittedAnswer,
                       bool correct, const QString &work, QString &error) const;
    bool statistics(qint64 userId, TaskStatistics &statistics, QString &error) const;
};
