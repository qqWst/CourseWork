#include "lessoneditordialog.h"
#include <functional>
#include <QDialogButtonBox>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QTextBrowser>
#include <QTextCursor>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

using namespace std;

namespace {

constexpr int maximumLectureBytes = 1024 * 1024;

}  // namespace

LessonEditorDialog::LessonEditorDialog(const QString &title, const QString &markdown,
                                       QWidget *parent)
    : QDialog(parent){
    setWindowTitle(QString("Редактор лекции"));
    resize(1040, 700);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(10);

    auto *titleRow = new QHBoxLayout;
    titleRow->addWidget(new QLabel(QString("Название:"), this));
    mTitle = new QLineEdit(title, this);
    mTitle->setMaxLength(200);
    mTitle->setPlaceholderText(QString("От 1 до 200 символов"));
    titleRow->addWidget(mTitle, 1);
    root->addLayout(titleRow);

    // Панель вставки разметки.
    auto *toolbar = new QHBoxLayout;
    toolbar->setSpacing(6);
    const auto addButton = [this, toolbar](const QString &text, const QString &tip,
                                           const std::function<void()> &handler) {
        auto *button = new QToolButton(this);
        button->setText(text);
        button->setToolTip(tip);
        button->setCursor(Qt::PointingHandCursor);
        connect(button, &QToolButton::clicked, this, handler);
        toolbar->addWidget(button);
    };
    addButton(QString("H2"), QString("Заголовок второго уровня"),
              [this] { insertLinePrefix(QString("## ")); });
    addButton(QString("B"), QString("Жирный"),
              [this] { wrapSelection(QString("**")); });
    addButton(QString("I"), QString("Курсив"),
              [this] { wrapSelection(QString("*")); });
    addButton(QString("`код`"), QString("Моноширинный фрагмент"),
              [this] { wrapSelection(QString("`")); });
    addButton(QString("• список"), QString("Пункт маркированного списка"),
              [this] { insertLinePrefix(QString("- ")); });
    addButton(QString("1."), QString("Пункт нумерованного списка"),
              [this] { insertLinePrefix(QString("1. ")); });
    addButton(QString("Формула"), QString("Блок с формулой или примером кода"),
              [this] { insertBlock(QString("\n```\n\n```\n")); });
    addButton(QString("Ссылка"), QString("Ссылка"),
              [this] { wrapSelection(QString("["), QString("](https://)")); });
    addButton(QString("Таблица"), QString("Заготовка таблицы"),
              [this] { insertBlock(QString("\n| A | B |\n|---|---|\n| 1 | 2 |\n")); });
    addButton(QString("Разделитель"), QString("Горизонтальная линия"),
              [this] { insertBlock(QString("\n---\n")); });
    toolbar->addStretch();
    root->addLayout(toolbar);

    auto *splitter = new QSplitter(Qt::Horizontal, this);
    mEditor = new QPlainTextEdit(splitter);
    mEditor->setPlainText(markdown);
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    mono.setPointSize(10);
    mEditor->setFont(mono);
    mEditor->setPlaceholderText(QString("Текст лекции в формате Markdown"));
    mPreview = new QTextBrowser(splitter);
    mPreview->setOpenExternalLinks(false);
    splitter->addWidget(mEditor);
    splitter->addWidget(mPreview);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);
    root->addWidget(splitter, 1);

    mStatus = new QLabel(this);
    mStatus->setObjectName(QString("hint"));
    mStatus->setWordWrap(true);
    root->addWidget(mStatus);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    mSaveButton = buttons->button(QDialogButtonBox::Save);
    mSaveButton->setText(QString("Сохранить"));
    mSaveButton->setObjectName(QString("primaryButton"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QString("Отмена"));
    root->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, this, [this] {
        const QString cleanTitle = mTitle->text().trimmed();
        const QString text = mEditor->toPlainText();
        if (cleanTitle.isEmpty()) {
            QMessageBox::warning(this, QString("Редактор лекции"),
                                 QString("Название лекции не может быть пустым."));
            mTitle->setFocus();
            return;
        }
        if (text.trimmed().isEmpty()) {
            QMessageBox::warning(this, QString("Редактор лекции"),
                                 QString("Текст лекции не может быть пустым."));
            mEditor->setFocus();
            return;
        }
        if (text.toUtf8().size() > maximumLectureBytes) {
            QMessageBox::warning(this, QString("Редактор лекции"),
                                 QString("Текст лекции превышает 1 МиБ — "
                                         "сократите его или разделите на две лекции."));
            return;
        }
        accept();
    });

    mPreviewTimer = new QTimer(this);
    mPreviewTimer->setSingleShot(true);
    mPreviewTimer->setInterval(300);
    connect(mPreviewTimer, &QTimer::timeout, this, [this] { refreshPreview(); });
    connect(mEditor, &QPlainTextEdit::textChanged, this, [this] {
        schedulePreview();
        updateStatus();
    });
    connect(mTitle, &QLineEdit::textChanged, this, [this] { updateStatus(); });

    refreshPreview();
    updateStatus();
}

QString LessonEditorDialog::lessonTitle() const{
    return mTitle->text().trimmed();
}

QString LessonEditorDialog::markdown() const
{
    return mEditor->toPlainText();
}

void LessonEditorDialog::schedulePreview(){
    mPreviewTimer->start();
}

void LessonEditorDialog::refreshPreview(){
    mPreview->setMarkdown(mEditor->toPlainText());
}

void LessonEditorDialog::updateStatus() {
    const int characters = static_cast<int>(mEditor->toPlainText().size());
    const qsizetype bytes = mEditor->toPlainText().toUtf8().size();
    mStatus->setText(QString("Символов: %1 · Байт: %2 из %3 · Markdown, предпросмотр справа.")
                         .arg(characters)
                         .arg(bytes)
                         .arg(maximumLectureBytes));
}

void LessonEditorDialog::wrapSelection(const QString &prefix, const QString &suffix) {
    QTextCursor cursor = mEditor->textCursor();
    const QString selected = cursor.selectedText();
    const QString closing = suffix.isEmpty() ? prefix : suffix;
    if (selected.isEmpty()) {
        cursor.insertText(prefix + closing);
        cursor.movePosition(QTextCursor::Left, QTextCursor::MoveAnchor, closing.size());
    } else {
        cursor.insertText(prefix + selected + closing);
    }
    mEditor->setTextCursor(cursor);
    mEditor->setFocus();
}

void LessonEditorDialog::insertLinePrefix(const QString &prefix) {
    QTextCursor cursor = mEditor->textCursor();
    cursor.movePosition(QTextCursor::StartOfLine);
    cursor.insertText(prefix);
    mEditor->setTextCursor(cursor);
    mEditor->setFocus();
}

void LessonEditorDialog::insertBlock(const QString &text) {
    QTextCursor cursor = mEditor->textCursor();
    cursor.insertText(text);
    mEditor->setTextCursor(cursor);
    mEditor->setFocus();
}