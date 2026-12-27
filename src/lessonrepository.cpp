#include "lessonrepository.h"
#include "sqlqueryloader.h"
#include "database.h"

#include <QByteArray>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariantList>

#include <utility>

using namespace std;

namespace {

constexpr qsizetype maximumLectureBytes = 1024 * 1024;

}  // namespace

struct BuiltInLesson {
    const char *key;
    const char *title;
    const char *resource;
};

const BuiltInLesson builtInLessons[] = {
    {"algebra", "Алгебраические структуры", ":/lectures/algebra.html"},
    {"modular-arithmetic", "Сравнения по модулю", ":/lectures/modular_arithmetic.html"},
    {"primes-euler", "Простые числа и функция Эйлера", ":/lectures/primes_euler.html"},
    {"euclid-inverse", "Алгоритм Евклида и обратный элемент", ":/lectures/euclid_inverse.html"},
    {"cpp-examples", "Реализация на C++", ":/lectures/cpp_examples.html"}
};

bool runLessonQuery(QSqlQuery &query, const QString &sql, const QVariantList &binds, QString &error) {
    if (!query.prepare(sql)) {
        error = Database::userMessage(query.lastError());
        return false;
    }
    for (const QVariant &value : binds) {
        query.addBindValue(value);
    }
    if (!query.exec()) {
        error = Database::userMessage(query.lastError());
        return false;
    }
    return true;
}

bool LessonRepository::ensureBuiltInLessons(QString &error) const {
    error.clear();

    QSqlDatabase database = Database::instance().connection();
    if (!database.transaction()) {
        error = Database::userMessage(database.lastError());
        return false;
    }

    QSqlQuery query(database);
    const QString insertSql = SqlQueryLoader::load(QString("insert_built_in_lesson"));

    if (!query.prepare(insertSql)) {
        error = Database::userMessage(query.lastError());
        database.rollback();
        return false;
    }

    for ( const BuiltInLesson &lesson : builtInLessons ) {
        QFile file(QString::fromUtf8(lesson.resource));
        if (!file.open(QIODevice::ReadOnly)) {
            error = QString("Не удалось прочитать встроенную лекцию «%1»: %2")
                        .arg(QString::fromUtf8(lesson.title), file.errorString());
            database.rollback();
            return false;
        }
        const QByteArray content = file.readAll();
        if ( content.isEmpty() || content.size() > maximumLectureBytes ) {
            error = QString("Встроенная лекция «%1» пуста или превышает 1 МиБ.")
                        .arg(QString::fromUtf8(lesson.title));
            database.rollback();
            return false;
        }
        query.bindValue(0, QString::fromUtf8(lesson.key));
        query.bindValue(1, QString::fromUtf8(lesson.title));
        query.bindValue(2, QString::fromUtf8(content));
        if (!(query.exec())) {
            error = QString("Не удалось загрузить лекцию «%1»: %2")
                        .arg(QString::fromUtf8(lesson.title),
                             Database::userMessage(query.lastError()));
            database.rollback();
            return false;
        }
    }
    if (!(database.commit())) {
        error = Database::userMessage(database.lastError());
        database.rollback();
        return false;
    }
    return true;
}

vector<LessonRecord> LessonRepository::list( QString &error) const {
    error.clear();
    vector<LessonRecord> result;
    QSqlQuery query(Database::instance().connection());

    if (!query.exec(SqlQueryLoader::load(QString("list_lessons")))) {
        error = Database::userMessage(query.lastError());
        return result;
    }

    while (query.next()) {
        LessonRecord lesson;
        lesson.id = query.value(0).toLongLong();
        lesson.title = query.value(1).toString();
        lesson.html = query.value(2).toString();
        lesson.builtIn = query.value(3).toBool();
        result.push_back(std::move(lesson));
    }

    return result;
}

QString LessonRepository::addImported(const QString &title, const QString &html, qint64 teacherId) const {
    QString error;
    const QString cleanTitle = title.trimmed();
    const QByteArray content = html.toUtf8();

    if (teacherId <= 0) {
        error = QString("Импорт лекций доступен только преподавателю.");
        return error;
    }
    if (cleanTitle.isEmpty() || cleanTitle.size() > 200) {
        error = QString("Название лекции должно содержать от 1 до 200 символов.");
        return error;
    }
    if (content.isEmpty() || content.size() > maximumLectureBytes) {
        error = QString("Текст лекции должен быть непустым и не превышать 1 МиБ.");
        return error;
    }
    if (content.contains('\0')) {
        error = QString("Текст лекции не может содержать нулевой байт.");
        return error;
    }

    QSqlQuery query(Database::instance().connection());

    if (!runLessonQuery(query, SqlQueryLoader::load(QString("insert_imported_lesson")),
             {QString("imported-%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces)),
              cleanTitle, html, teacherId}, error)) { return error; }

    if (query.numRowsAffected() != 1) {
        error = QString("Импорт лекций доступен только преподавателю.");
        return error;
    }

    return QString();
}

QString LessonRepository::updateLesson(qint64 lessonId, const QString &title,
                                       const QString &html, qint64 teacherId) const {
    const QString cleanTitle = title.trimmed();
    const QByteArray content = html.toUtf8();

    if (teacherId <= 0) {
        return QString("Редактирование лекций доступно только преподавателю.");
    }
    if (lessonId <= 0) {
        return QString("Лекция не выбрана.");
    }
    if (cleanTitle.isEmpty() || cleanTitle.size() > 200) {
        return QString("Название лекции должно содержать от 1 до 200 символов.");
    }
    if (content.isEmpty() || content.size() > maximumLectureBytes) {
        return QString("Текст лекции должен быть непустым и не превышать 1 МиБ.");
    }
    if (content.contains('\0')) {
        return QString("Текст лекции не может содержать нулевой байт.");
    }
    QSqlQuery query(Database::instance().connection());
    QString error;
    if (!runLessonQuery(query, SqlQueryLoader::load(QString("update_lesson")),
                        {cleanTitle, html, lessonId, teacherId}, error)) {
        return error;
    }
    if (query.numRowsAffected() != 1) {
        return QString("Лекция не найдена или редактирование недоступно.");
    }
    return QString();
}

QString LessonRepository::removeLesson(qint64 lessonId, qint64 teacherId) const {
    if (teacherId <= 0) {
        return QString("Удаление лекций доступно только преподавателю.");
    }
    if (lessonId <= 0) {
        return QString("Лекция не выбрана.");
    }

    QSqlQuery query(Database::instance().connection());
    QString error;
    if (!runLessonQuery(query, SqlQueryLoader::load(QString("delete_lesson")),
                        {lessonId, teacherId}, error)) {
        return error;
    }
    if (query.numRowsAffected() != 1) {
        return QString("Эту лекцию удалить нельзя: она встроенная или уже удалена.");
    }
    return QString();
}