#pragma once

#include <QString>
#include <QtGlobal>
#include <vector>

using namespace std;

struct LessonRecord {
    qint64 id = 0;
    QString title;
    QString html;        // содержимое лекции в HTML
    bool builtIn = false; // встроенную лекцию удалять нельзя
};

class LessonRepository {
public:
    bool ensureBuiltInLessons(QString &error) const;
    vector<LessonRecord> list(QString &error) const;
    QString addImported(const QString &title, const QString &html, qint64 teacherId) const;
    QString updateLesson(qint64 lessonId, const QString &title, const QString &html,
                         qint64 teacherId) const;
    QString removeLesson(qint64 lessonId, qint64 teacherId) const;
};