#pragma once

#include "task.h"

#include <QString>
#include <vector>

class ExportService final {
public:
    static QString exportDirectory();
    static QString filePathFor(CryptoMath::Algorithm algorithm);
    static bool writeJson(const QString &path, const std::vector<TaskRecord> &tasks,
                          QString &error);
    static bool readJson(const QString &path, std::vector<TaskRecord> &tasks,
                         QString &error);
};
