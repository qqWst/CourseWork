#pragma once

#include <QDialog>
#include <QString>

using namespace std;

class QLabel;
class QLineEdit;
class QPushButton;
class QTextCharFormat;
class QTextEdit;

class LessonEditorDialog : public QDialog {
public:
    LessonEditorDialog(const QString &title, const QString &html,
                       QWidget *parent = nullptr);

    QString lessonTitle() const;
    QString html() const;

private:
    void mergeFormat(const QTextCharFormat &format);
    void toggleBold();
    void toggleItalic();
    void toggleUnderline();
    void toggleMonospace();
    void setHeading(int level);
    void applyList(bool numbered);
    void resetFormatting();
    void updateStatus();

    QLineEdit *mTitle = nullptr;
    QTextEdit *mEditor = nullptr;
    QLabel *mStatus = nullptr;
    QPushButton *mSaveButton = nullptr;
};