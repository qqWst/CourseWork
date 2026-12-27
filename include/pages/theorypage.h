#pragma once

#include "lessoneditordialog.h"
#include "lessonrepository.h"
#include "user.h"

#include <QWidget>
#include <vector>

using namespace std;

class QLabel;
class QListWidget;
class QPushButton;
class QTextBrowser;

class TheoryPage : public QWidget {
public:
    explicit TheoryPage(User user, QWidget *parent = nullptr);
    void refresh();

private:
    void loadTopic(int row);
    void importLesson();
    void exportLesson();
    void importPdfLesson();
    void exportPdfLesson();
    void editLesson();

    QPushButton *mEditButton = nullptr;

    QString chooseMarkdownFile(const QString &title, const QString &defaultName,
                               bool forSaving);
    QString choosePdfFile(const QString &title, const QString &defaultName,
                          bool forSaving);
    bool exportPdf(const LessonRecord &lesson, const QString &path, QString &error);

    User mUser;
    LessonRepository mRepository;
    vector<LessonRecord> mLessons;

    QListWidget *mTopics = nullptr;
    QTextBrowser *mBrowser = nullptr;
    QLabel *mFeedback = nullptr;
    QPushButton *mImportButton = nullptr;
    QPushButton *mExportButton = nullptr;
    QPushButton *mImportPdfButton = nullptr;
    QPushButton *mExportPdfButton = nullptr;
};