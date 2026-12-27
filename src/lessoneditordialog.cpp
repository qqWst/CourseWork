#include "lessoneditordialog.h"

#include <QDialogButtonBox>
#include <QFont>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTextBlockFormat>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextEdit>
#include <QTextList>
#include <QTextListFormat>
#include <QToolButton>
#include <QVBoxLayout>

#include <functional>

using namespace std;

namespace {

constexpr qsizetype maximumLectureBytes = 1024 * 1024;

}  // namespace

LessonEditorDialog::LessonEditorDialog(const QString &title, const QString &html,
                                       QWidget *parent)
    : QDialog(parent) {
    setWindowTitle(QString("Редактор лекции"));
    resize(1000, 700);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(10);

    auto *titleRow = new QHBoxLayout;
    auto *titleLabel = new QLabel(QString("Название:"), this);
    QFont labelFont = titleLabel->font();
    labelFont.setBold(true);
    titleLabel->setFont(labelFont);
    mTitle = new QLineEdit(title, this);
    mTitle->setMaxLength(200);
    mTitle->setPlaceholderText(QString("От 1 до 200 символов"));
    titleRow->addWidget(titleLabel);
    titleRow->addWidget(mTitle, 1);
    root->addLayout(titleRow);

    // Панель форматирования: работает с выделением, как в обычном редакторе
    auto *toolbar = new QHBoxLayout;
    toolbar->setSpacing(6);
    const auto addButton = [this, toolbar](const QString &text, const QString &tip,
                                           auto handler) {
        auto *button = new QToolButton(this);
        button->setText(text);
        button->setToolTip(tip);
        button->setCursor(Qt::PointingHandCursor);
        connect(button, &QToolButton::clicked, this, handler);
        toolbar->addWidget(button);
    };
    addButton(QString("Ж"), QString("Полужирный"),
              [this] { toggleBold(); });
    addButton(QString("К"), QString("Курсив"),
              [this] { toggleItalic(); });
    addButton(QString("Ч"), QString("Подчёркнутый"),
              [this] { toggleUnderline(); });
    addButton(QString("Моно"), QString("Моноширинный шрифт (код, формулы)"),
              [this] { toggleMonospace(); });
    addButton(QString("Заголовок 1"), QString("Крупный заголовок"),
              [this] { setHeading(1); });
    addButton(QString("Заголовок 2"), QString("Подзаголовок"),
              [this] { setHeading(2); });
    addButton(QString("• список"), QString("Маркированный список"),
              [this] { applyList(false); });
    addButton(QString("1. список"), QString("Нумерованный список"),
              [this] { applyList(true); });
    addButton(QString("Сброс"), QString("Убрать форматирование"),
              [this] { resetFormatting(); });
    toolbar->addStretch();
    root->addLayout(toolbar);

    mEditor = new QTextEdit(this);
    mEditor->setAcceptRichText(true);
    mEditor->setPlaceholderText(QString("Текст лекции. Форматирование — кнопками сверху."));
    mEditor->setHtml(html);
    QFont editorFont = font();
    editorFont.setPointSize(11);
    mEditor->setFont(editorFont);
    mEditor->setTabStopDistance(24);
    root->addWidget(mEditor, 1);

    mStatus = new QLabel(this);
    mStatus->setObjectName(QString("hint"));
    mStatus->setWordWrap(true);
    root->addWidget(mStatus);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    mSaveButton = buttons->button(QDialogButtonBox::Save);
    mSaveButton->setText(QString("Сохранить"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QString("Отмена"));
    root->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, this, [this] {
        if (mTitle->text().trimmed().isEmpty()) {
            QMessageBox::warning(this, QString("Редактор лекции"),
                                 QString("Название лекции не может быть пустым."));
            mTitle->setFocus();
            return;
        }
        if (mEditor->toPlainText().trimmed().isEmpty()) {
            QMessageBox::warning(this, QString("Редактор лекции"),
                                 QString("Текст лекции не может быть пустым."));
            mEditor->setFocus();
            return;
        }
        if (mEditor->document()->toHtml().toUtf8().size() > maximumLectureBytes) {
            QMessageBox::warning(this, QString("Редактор лекции"),
                                 QString("Текст лекции превышает 1 МиБ — "
                                         "сократите его или разделите на две лекции."));
            return;
        }
        accept();
    });
    connect(mEditor, &QTextEdit::textChanged, this, [this] { updateStatus(); });

    updateStatus();
}

QString LessonEditorDialog::lessonTitle() const {
    return mTitle->text().trimmed();
}

QString LessonEditorDialog::html() const {
    return mEditor->document()->toHtml();
}

void LessonEditorDialog::mergeFormat(const QTextCharFormat &format) {
    QTextCursor cursor = mEditor->textCursor();
    if (!cursor.hasSelection()) {
        cursor.select(QTextCursor::WordUnderCursor);
    }
    cursor.mergeCharFormat(format);
    mEditor->mergeCurrentCharFormat(format);
    mEditor->setFocus();
}

void LessonEditorDialog::toggleBold() {
    QTextCharFormat format;
    const int weight = mEditor->textCursor().charFormat().fontWeight();
    format.setFontWeight(weight >= QFont::Bold ? QFont::Normal : QFont::Bold);
    mergeFormat(format);
}

void LessonEditorDialog::toggleItalic() {
    QTextCharFormat format;
    format.setFontItalic(!mEditor->textCursor().charFormat().fontItalic());
    mergeFormat(format);
}

void LessonEditorDialog::toggleUnderline() {
    QTextCharFormat format;
    format.setFontUnderline(!mEditor->textCursor().charFormat().fontUnderline());
    mergeFormat(format);
}

void LessonEditorDialog::toggleMonospace() {
    QTextCharFormat format;
    format.setFontFixedPitch(true);
    format.setFontFamilies({QString("Courier New"), QString("Consolas")});
    mergeFormat(format);
}

void LessonEditorDialog::setHeading(int level) {
    QTextCursor cursor = mEditor->textCursor();
    cursor.beginEditBlock();

    QTextBlockFormat blockFormat = cursor.blockFormat();
    blockFormat.setHeadingLevel(level);
    blockFormat.setTopMargin(level == 1 ? 14 : 10);
    blockFormat.setBottomMargin(6);
    cursor.setBlockFormat(blockFormat);

    QTextCharFormat charFormat;
    charFormat.setFontWeight(QFont::Bold);
    charFormat.setFontPointSize(level == 1 ? 20 : 15);
    cursor.select(QTextCursor::BlockUnderCursor);
    cursor.mergeCharFormat(charFormat);

    cursor.endEditBlock();
    mEditor->setTextCursor(cursor);
    mEditor->setFocus();
}

void LessonEditorDialog::applyList(bool numbered) {
    QTextCursor cursor = mEditor->textCursor();
    cursor.beginEditBlock();

    QTextListFormat format;
    format.setStyle(numbered ? QTextListFormat::ListDecimal : QTextListFormat::ListDisc);
    format.setIndent(cursor.blockFormat().indent() + 1);
    if (QTextList *list = cursor.currentList()) {
        list->setFormat(format);
    } else {
        cursor.createList(format);
    }

    cursor.endEditBlock();
    mEditor->setFocus();
}

void LessonEditorDialog::resetFormatting() {
    QTextCursor cursor = mEditor->textCursor();
    cursor.beginEditBlock();
    cursor.setCharFormat(QTextCharFormat());
    QTextBlockFormat blockFormat;
    blockFormat.setHeadingLevel(0);
    cursor.setBlockFormat(blockFormat);
    cursor.endEditBlock();
    mEditor->setFocus();
}

void LessonEditorDialog::updateStatus() {
    const int characters = static_cast<int>(mEditor->toPlainText().size());
    const qsizetype bytes = mEditor->document()->toHtml().toUtf8().size();
    mStatus->setText(QString("Символов: %1 · Размер: %2 КБ из %3 КБ · форматирование применяется к выделению.")
                         .arg(characters)
                         .arg(bytes / 1024)
                         .arg(maximumLectureBytes / 1024));
}