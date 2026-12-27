#pragma once

#include <QString>
#include <QtGlobal>
#include <vector>

using namespace std;

struct LessonRecord {
    qint64 id = 0;
    QString title;
    QString markdown;
};

class LessonRepository {
public:
    bool ensureBuiltInLessons(QString &error) const;
    vector<LessonRecord> list(QString &error) const;
    QString addImported(const QString &title, const QString &markdown, qint64 teacherId) const;
    QString updateLesson(qint64 lessonId, const QString &title
                        , const QString &markdown, qint64 teacherId) const;
};
