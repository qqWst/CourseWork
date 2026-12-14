#include "exportservice.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

#include <cmath>
#include <string>
#include <utility>

using namespace std;

namespace {
constexpr qint64 kMaximumExportBytes = 8 * 1024 * 1024;
constexpr int kMaximumExportRows = 10'000;

bool isInsideExportDirectory(const QString &path)
{
    const QString root = QDir(ExportService::exportDirectory()).canonicalPath();
    const QFileInfo info(path);
    return !root.isEmpty() && QDir(info.absolutePath()).canonicalPath() == root &&
           info.suffix().compare(QStringLiteral("json"), Qt::CaseInsensitive) == 0 &&
           !info.isSymLink();
}

bool readInteger(const QJsonValue &value, qint64 &result)
{
    if (!value.isDouble()) {
        return false;
    }
    const double number = value.toDouble();
    if (!isfinite(number) || floor(number) != number ||
        number < 0.0 || number > static_cast<double>(CryptoMath::kMaximumOperand)) {
        return false;
    }
    result = static_cast<qint64>(number);
    return true;
}
}

QString ExportService::exportDirectory()
{
    QString root = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (root.isEmpty()) {
        root = QDir(QDir::homePath()).filePath(QStringLiteral(".cryptomath-educator"));
    }
    const QString directory = QDir(root).filePath(QStringLiteral("exports"));
    QDir().mkpath(directory);
    return QDir(directory).absolutePath();
}

QString ExportService::filePathFor(CryptoMath::Algorithm algorithm)
{
    const QString key = QString::fromStdString(CryptoMath::algorithmKey(algorithm));
    if (key.isEmpty()) {
        return {};
    }
    return QDir(exportDirectory()).filePath(QStringLiteral("tasks_%1.json").arg(key));
}

bool ExportService::writeJson(const QString &path, const vector<TaskRecord> &tasks,
                              QString &error)
{
    error.clear();
    if (tasks.size() > static_cast<size_t>(kMaximumExportRows) ||
        !isInsideExportDirectory(path)) {
        error = QStringLiteral("Путь или объём выборки не разрешён для экспорта.");
        return false;
    }

    QJsonArray rows;
    for (const TaskRecord &task : tasks) {
        QJsonObject row;
        row.insert(QStringLiteral("id"), QString::number(task.id));
        row.insert(QStringLiteral("title"), task.title);
        row.insert(QStringLiteral("algorithm"),
                   QString::fromStdString(CryptoMath::algorithmKey(task.algorithm)));
        row.insert(QStringLiteral("a"), static_cast<double>(task.a));
        row.insert(QStringLiteral("b"), static_cast<double>(task.b));
        row.insert(QStringLiteral("n"), static_cast<double>(task.n));
        row.insert(QStringLiteral("expected_result"), static_cast<double>(task.expectedResult));
        row.insert(QStringLiteral("solved"), task.solved);
        rows.append(row);
    }

    QJsonObject documentObject;
    documentObject.insert(QStringLiteral("format"), QStringLiteral("CryptoMathEducator task export"));
    documentObject.insert(QStringLiteral("format_version"), 1);
    documentObject.insert(QStringLiteral("created_at"),
                          QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    documentObject.insert(QStringLiteral("tasks"), rows);

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        error = QStringLiteral("Не удалось открыть файл выборки для записи. Проверьте права доступа.");
        return false;
    }
    const QByteArray data = QJsonDocument(documentObject).toJson(QJsonDocument::Indented);
    if (file.write(data) != data.size()) {
        file.cancelWriting();
        error = QStringLiteral("Не удалось полностью записать файл выборки.");
        return false;
    }
    if (!file.commit()) {
        error = QStringLiteral("Не удалось завершить запись файла выборки.");
        return false;
    }
    return true;
}

bool ExportService::readJson(const QString &path, vector<TaskRecord> &tasks,
                             QString &error)
{
    error.clear();
    tasks.clear();
    if (!isInsideExportDirectory(path)) {
        error = QStringLiteral("Открывать разрешено только JSON-файлы из каталога выборок приложения.");
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = QStringLiteral("Не удалось открыть файл выборки. Сначала создайте его на вкладке заданий.");
        return false;
    }
    if (file.size() > kMaximumExportBytes) {
        error = QStringLiteral("Файл выборки превышает допустимый размер 8 МиБ.");
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        error = QStringLiteral("Файл выборки имеет неверный формат JSON.");
        return false;
    }
    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("format")).toString() !=
            QStringLiteral("CryptoMathEducator task export") ||
        root.value(QStringLiteral("format_version")).toInt(-1) != 1 ||
        !root.value(QStringLiteral("tasks")).isArray()) {
        error = QStringLiteral("Версия или структура файла выборки не поддерживается.");
        return false;
    }

    const QJsonArray rows = root.value(QStringLiteral("tasks")).toArray();
    if (rows.size() > kMaximumExportRows) {
        error = QStringLiteral("Файл содержит слишком много записей.");
        return false;
    }
    vector<TaskRecord> parsed;
    parsed.reserve(static_cast<size_t>(rows.size()));
    for (const QJsonValue &value : rows) {
        if (!value.isObject()) {
            error = QStringLiteral("В файле найдена запись неверного формата.");
            return false;
        }
        const QJsonObject row = value.toObject();
        TaskRecord task;
        bool idOk = false;
        task.id = row.value(QStringLiteral("id")).toString().toLongLong(&idOk);
        const string key = row.value(QStringLiteral("algorithm")).toString().toStdString();
        task.title = row.value(QStringLiteral("title")).toString();
        if (!idOk || task.id <= 0 || task.title.trimmed().isEmpty() ||
            !CryptoMath::algorithmFromKey(key, task.algorithm) ||
            !readInteger(row.value(QStringLiteral("a")), task.a) ||
            !readInteger(row.value(QStringLiteral("b")), task.b) ||
            !readInteger(row.value(QStringLiteral("n")), task.n) ||
            !readInteger(row.value(QStringLiteral("expected_result")), task.expectedResult) ||
            !row.value(QStringLiteral("solved")).isBool()) {
            error = QStringLiteral("Одна из записей выборки содержит неверные поля.");
            return false;
        }
        task.solved = row.value(QStringLiteral("solved")).toBool();

        CryptoMath::Solution solution;
        string mathError;
        if (!CryptoMath::solve(mathInput(task), solution, mathError) ||
            solution.answer != task.expectedResult) {
            error = QStringLiteral("Эталонный ответ в файле не соответствует входным данным.");
            return false;
        }
        parsed.push_back(move(task));
    }
    tasks = move(parsed);
    return true;
}
