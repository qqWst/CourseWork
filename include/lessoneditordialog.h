#pragma once

#include <QDialog>
#include <QString>

using namespace std;

class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTextBrowser;
class QTimer;

class LessonEditorDialog : public QDialog {
public:
    LessonEditorDialog(const QString &title, const QString &markdown,
                       QWidget *parent = nullptr);

    QString lessonTitle() const;
    QString markdown() const;

private:
    void schedulePreview();
    void refreshPreview();
    void updateStatus();
    void wrapSelection(const QString &prefix, const QString &suffix = QString());
    void insertLinePrefix(const QString &prefix);
    void insertBlock(const QString &text);

    QLineEdit *mTitle = nullptr;
    QPlainTextEdit *mEditor = nullptr;
    QTextBrowser *mPreview = nullptr;
    QLabel *mStatus = nullptr;
    QPushButton *mSaveButton = nullptr;
    QTimer *mPreviewTimer = nullptr;
};