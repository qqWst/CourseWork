#include "taskrepository.h"

#include "database.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <QVariantList>

#include <string>
#include <utility>

using namespace std;

namespace {
QString sortColumn(TaskSortField field)
{
    switch (field) {
    case TaskSortField::Id:
        return QStringLiteral("task_id");
    case TaskSortField::Title:
        return QStringLiteral("lower(title)");
    case TaskSortField::Algorithm:
        return QStringLiteral("algorithm");
    case TaskSortField::OperandA:
        return QStringLiteral("operand_a");
    case TaskSortField::OperandB:
        return QStringLiteral("operand_b");
    case TaskSortField::Modulus:
        return QStringLiteral("modulus");
    case TaskSortField::ExpectedResult:
        return QStringLiteral("expected_result");
    case TaskSortField::Status:
        return QStringLiteral("is_solved");
    }
    return QStringLiteral("task_id");
}

bool beginTransaction(QSqlDatabase &database, QString &error)
{
    if (database.transaction()) {
        return true;
    }
    error = Database::userMessage(database.lastError());
    return false;
}

bool failTransaction(QSqlDatabase &database, const QSqlError &cause, QString &error)
{
    database.rollback();
    error = Database::userMessage(cause);
    return false;
}

bool finishTransaction(QSqlDatabase &database, QString &error)
{
    if (database.commit()) {
        return true;
    }
    error = Database::userMessage(database.lastError());
    database.rollback();
    return false;
}

bool calculateExpected(const TaskRecord &task, qint64 &expected, QString &error)
{
    CryptoMath::Solution solution;
    string mathError;
    if (!CryptoMath::solve(mathInput(task), solution, mathError)) {
        error = QString::fromUtf8(mathError.c_str());
        return false;
    }
    expected = static_cast<qint64>(solution.answer);
    return true;
}

bool readTask(QSqlQuery &query, TaskRecord &task, QString &error)
{
    CryptoMath::Algorithm algorithm;
    const string key = query.value(2).toString().toStdString();
    if (!CryptoMath::algorithmFromKey(key, algorithm)) {
        error = QStringLiteral("В базе обнаружен неизвестный тип задания.");
        return false;
    }
    task.id = query.value(0).toLongLong();
    task.title = query.value(1).toString();
    task.algorithm = algorithm;
    task.a = query.value(3).toLongLong();
    task.b = query.value(4).toLongLong();
    task.n = query.value(5).toLongLong();
    task.expectedResult = query.value(6).toLongLong();
    task.solved = query.value(7).toBool();
    CryptoMath::Solution solution;
    string mathError;
    if (task.id <= 0 || task.title.trimmed().isEmpty() ||
        !CryptoMath::solve(mathInput(task), solution, mathError) ||
        solution.answer != task.expectedResult) {
        error = QStringLiteral("В базе обнаружена некорректная карточка задания.");
        return false;
    }
    return true;
}

QString taskSelectColumns()
{
    return QStringLiteral(
        "SELECT task_id, title, algorithm, operand_a, operand_b, modulus, "
        "expected_result, is_solved FROM practice_task ");
}
}

vector<TaskRecord> TaskRepository::listForUser(qint64 userId, const TaskFilter &filter,
                                                     QString &error) const
{
    error.clear();
    vector<TaskRecord> result;
    QString sql = taskSelectColumns() + QStringLiteral("WHERE owner_id = ? ");
    QVariantList parameters;
    parameters << userId;

    if (filter.id.has_value()) {
        sql += QStringLiteral("AND task_id = ? ");
        parameters << *filter.id;
    }
    if (filter.algorithm.has_value()) {
        sql += QStringLiteral("AND algorithm = ? ");
        parameters << QString::fromStdString(CryptoMath::algorithmKey(*filter.algorithm));
    }
    if (filter.solved.has_value()) {
        sql += QStringLiteral("AND is_solved = ? ");
        parameters << *filter.solved;
    }

    sql += QStringLiteral("ORDER BY %1 %2, task_id ASC")
               .arg(sortColumn(filter.sortField))
               .arg(filter.ascending ? QStringLiteral("ASC") : QStringLiteral("DESC"));

    QSqlQuery query(Database::instance().connection());
    if (!query.prepare(sql)) {
        error = Database::userMessage(query.lastError());
        return result;
    }
    for (const QVariant &parameter : parameters) {
        query.addBindValue(parameter);
    }
    if (!query.exec()) {
        error = Database::userMessage(query.lastError());
        return result;
    }

    while (query.next()) {
        TaskRecord task;
        if (!readTask(query, task, error)) {
            result.clear();
            return result;
        }
        result.push_back(move(task));
    }
    return result;
}

bool TaskRepository::create(qint64 userId, TaskRecord &task, QString &error) const
{
    error.clear();
    qint64 expected = 0;
    if (!calculateExpected(task, expected, error)) {
        return false;
    }

    QSqlDatabase database = Database::instance().connection();
    if (!beginTransaction(database, error)) {
        return false;
    }
    QSqlQuery query(database);
    if (!query.prepare(QStringLiteral(
            "INSERT INTO practice_task "
            "(owner_id, title, algorithm, operand_a, operand_b, modulus, expected_result) "
            "VALUES (?, ?, ?, ?, ?, ?, ?) RETURNING task_id"))) {
        return failTransaction(database, query.lastError(), error);
    }
    query.addBindValue(userId);
    query.addBindValue(task.title.trimmed());
    query.addBindValue(QString::fromStdString(CryptoMath::algorithmKey(task.algorithm)));
    query.addBindValue(task.a);
    query.addBindValue(task.b);
    query.addBindValue(task.n);
    query.addBindValue(expected);
    if (!query.exec()) {
        return failTransaction(database, query.lastError(), error);
    }
    if (!query.next()) {
        database.rollback();
        error = QStringLiteral("Задание не сохранено: PostgreSQL не вернул идентификатор.");
        return false;
    }
    const qint64 newId = query.value(0).toLongLong();
    query.finish();
    if (!finishTransaction(database, error)) {
        return false;
    }
    task.id = newId;
    task.expectedResult = expected;
    task.solved = false;
    return true;
}

bool TaskRepository::update(qint64 userId, TaskRecord &task, QString &error) const
{
    error.clear();
    qint64 expected = 0;
    if (!calculateExpected(task, expected, error)) {
        return false;
    }

    QSqlDatabase database = Database::instance().connection();
    if (!beginTransaction(database, error)) {
        return false;
    }
    QSqlQuery query(database);
    if (!query.prepare(QStringLiteral(
            "UPDATE practice_task SET title = ?, algorithm = ?, operand_a = ?, operand_b = ?, "
            "modulus = ?, expected_result = ?, is_solved = FALSE, updated_at = CURRENT_TIMESTAMP "
            "WHERE task_id = ? AND owner_id = ?"))) {
        return failTransaction(database, query.lastError(), error);
    }
    query.addBindValue(task.title.trimmed());
    query.addBindValue(QString::fromStdString(CryptoMath::algorithmKey(task.algorithm)));
    query.addBindValue(task.a);
    query.addBindValue(task.b);
    query.addBindValue(task.n);
    query.addBindValue(expected);
    query.addBindValue(task.id);
    query.addBindValue(userId);
    if (!query.exec()) {
        return failTransaction(database, query.lastError(), error);
    }
    if (query.numRowsAffected() != 1) {
        database.rollback();
        error = QStringLiteral("Задание не найдено или недоступно этому пользователю.");
        return false;
    }
    if (!finishTransaction(database, error)) {
        return false;
    }
    task.expectedResult = expected;
    task.solved = false;
    return true;
}

bool TaskRepository::remove(qint64 userId, qint64 taskId, QString &error) const
{
    error.clear();
    QSqlDatabase database = Database::instance().connection();
    if (!beginTransaction(database, error)) {
        return false;
    }
    QSqlQuery query(database);
    if (!query.prepare(QStringLiteral(
            "DELETE FROM practice_task WHERE task_id = ? AND owner_id = ?"))) {
        return failTransaction(database, query.lastError(), error);
    }
    query.addBindValue(taskId);
    query.addBindValue(userId);
    if (!query.exec()) {
        return failTransaction(database, query.lastError(), error);
    }
    if (query.numRowsAffected() != 1) {
        database.rollback();
        error = QStringLiteral("Задание не найдено или уже удалено.");
        return false;
    }
    return finishTransaction(database, error);
}

bool TaskRepository::recordAttempt(qint64 userId, qint64 taskId, qint64 submittedAnswer,
                                   bool correct, const QString &work, QString &error) const
{
    error.clear();
    if (taskId <= 0) {
        error = QStringLiteral("Временное задание не сохраняется в истории.");
        return false;
    }

    QSqlDatabase database = Database::instance().connection();
    if (!beginTransaction(database, error)) {
        return false;
    }
    QSqlQuery insert(database);
    if (!insert.prepare(QStringLiteral(
            "INSERT INTO task_attempt (owner_id, task_id, submitted_answer, is_correct, work_shown) "
            "SELECT ?, task_id, ?, ?, ? FROM practice_task WHERE task_id = ? AND owner_id = ? "
            "RETURNING attempt_id"))) {
        return failTransaction(database, insert.lastError(), error);
    }
    insert.addBindValue(userId);
    insert.addBindValue(submittedAnswer);
    insert.addBindValue(correct);
    insert.addBindValue(work.left(5000));
    insert.addBindValue(taskId);
    insert.addBindValue(userId);
    if (!insert.exec()) {
        return failTransaction(database, insert.lastError(), error);
    }
    if (!insert.next()) {
        database.rollback();
        error = QStringLiteral("Не удалось сохранить попытку: задание больше не доступно.");
        return false;
    }
    insert.finish();

    if (correct) {
        QSqlQuery update(database);
        if (!update.prepare(QStringLiteral(
                "UPDATE practice_task SET is_solved = TRUE, updated_at = CURRENT_TIMESTAMP "
                "WHERE task_id = ? AND owner_id = ?"))) {
            return failTransaction(database, update.lastError(), error);
        }
        update.addBindValue(taskId);
        update.addBindValue(userId);
        if (!update.exec() || update.numRowsAffected() != 1) {
            return failTransaction(database, update.lastError(), error);
        }
    }
    return finishTransaction(database, error);
}

bool TaskRepository::statistics(qint64 userId, TaskStatistics &statisticsResult,
                                QString &error) const
{
    error.clear();
    QSqlQuery query(Database::instance().connection());
    if (!query.prepare(QStringLiteral(
            "SELECT COUNT(*), COUNT(*) FILTER (WHERE is_solved), "
            "(SELECT COUNT(*) FROM task_attempt WHERE owner_id = ?) "
            "FROM practice_task WHERE owner_id = ?"))) {
        error = Database::userMessage(query.lastError());
        return false;
    }
    query.addBindValue(userId);
    query.addBindValue(userId);
    if (!query.exec() || !query.next()) {
        error = Database::userMessage(query.lastError());
        return false;
    }
    statisticsResult.totalTasks = query.value(0).toLongLong();
    statisticsResult.solvedTasks = query.value(1).toLongLong();
    statisticsResult.attempts = query.value(2).toLongLong();
    return true;
}
