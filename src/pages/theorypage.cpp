#include "pages/theorypage.h"

#ifdef CRYPTOMATH_HAS_PDF
#  include <QPdfDocument>
#endif

#include <QByteArray>
#include <QFile>
#include <QFileDevice>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMarginsF>
#include <QMessageBox>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QPushButton>
#include <QSaveFile>
#include <QSplitter>
#include <QStringList>
#include <QTextBrowser>
#include <QTextDocument>
#include <QVBoxLayout>

#include <cstddef>
#include <initializer_list>

using namespace std;

namespace {

constexpr qsizetype maximumLectureBytes = 1024 * 1024;

QString suggestedMarkdownFileName(const QString &title) {
    QString name = title.trimmed();
    const QString forbidden = QString("\\/:*?\"<>|");
    for (qsizetype index = 0; index < name.size(); ++index) {
        if (forbidden.contains(name.at(index))) {
            name[index] = QLatin1Char('_');
        }
    }
    if (name.isEmpty()) {
        name = QString("lecture");
    }
    if (QFileInfo(name).suffix().compare(QString("md"), Qt::CaseInsensitive) != 0) {
        name += QString(".md");
    }
    return name;
}

QString suggestedPdfFileName(const QString &title) {
    QString name = suggestedMarkdownFileName(title);
    if (name.endsWith(QString(".md"), Qt::CaseInsensitive)) {
        name.chop(3);
    }
    return name + QString(".pdf");
}

// Текст PDF -> Markdown: строки склеиваются в абзацы, заголовок = имя файла.
QString markdownFromPdfText(const QString &title, const QString &text) {
    QStringList paragraphs;
    QString current;
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (const QString &raw : lines) {
        const QString line = raw.simplified();
        if (line.isEmpty()) {
            if (!current.isEmpty()) {
                paragraphs << current;
                current.clear();
            }
            continue;
        }
        if (!current.isEmpty()) {
            current += QLatin1Char(' ');
        }
        current += line;
        const QChar last = line.at(line.size() - 1);
        if (last == QLatin1Char('.') || last == QLatin1Char('!') ||
            last == QLatin1Char('?') || last == QLatin1Char(':')) {
            paragraphs << current;
            current.clear();
        }
    }
    if (!current.isEmpty()) {
        paragraphs << current;
    }

    QString markdown = QString("# %1\n\n").arg(title);
    for (const QString &paragraph : paragraphs) {
        markdown += paragraph + QString("\n\n");
    }
    return markdown;
}

#ifdef CRYPTOMATH_HAS_PDF
QString textFromPdf(const QString &path, QString &error) {
    error.clear();
    QPdfDocument document;
    if (document.load(path) != QPdfDocument::Error::None) {
        error = QString("Не удалось прочитать PDF: файл повреждён, защищён паролем "
                        "или не является PDF-документом.");
        return QString();
    }
    QString text;
    for (int page = 0; page < document.pageCount(); ++page) {
        text += document.getAllText(page).text();
        text += QLatin1Char('\n');
    }
    return text;
}
#endif

}  // namespace

TheoryPage::TheoryPage(User user, QWidget *parent)
    : QWidget(parent), mUser(user) {

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(8);

    auto *toolbar = new QHBoxLayout;
    mFeedback = new QLabel(this);
    mFeedback->setObjectName(QString("hint"));
    mFeedback->setWordWrap(true);
    mImportButton = new QPushButton(QString("Импортировать .md…"), this);
    mImportButton->setObjectName(QString("primaryButton"));
    mImportPdfButton = new QPushButton(QString("Импортировать PDF…"), this);
    mImportPdfButton->setObjectName(QString("secondaryButton"));
    mExportButton = new QPushButton(QString("Экспортировать .md…"), this);
    mExportButton->setObjectName(QString("secondaryButton"));
    mExportPdfButton = new QPushButton(QString("Экспортировать PDF…"), this);
    mExportPdfButton->setObjectName(QString("secondaryButton"));
        mEditButton = new QPushButton(QString("Редактировать…"), this);
    mEditButton->setObjectName(QString("secondaryButton"));
    mEditButton->setVisible(isTeacher);
    mEditButton->setEnabled(false);
    const bool isTeacher = mUser.role == UserRole::Teacher;
    for (QPushButton *button : {mImportButton, mImportPdfButton, mEditButton,
                                mExportButton, mExportPdfButton}) {
        button->setVisible(isTeacher);
    }
    mExportButton->setEnabled(false);
    mExportPdfButton->setEnabled(false);
#ifndef CRYPTOMATH_HAS_PDF
    mImportPdfButton->setEnabled(false);
    mImportPdfButton->setToolTip(
        QString("Сборка выполнена без модуля Qt PDF — импорт PDF недоступен."));
#endif
    toolbar->addWidget(mFeedback, 1);
    toolbar->addWidget(mImportButton);
    toolbar->addWidget(mImportPdfButton);
    toolbar->addWidget(mEditButton);
    toolbar->addWidget(mExportButton);
    toolbar->addWidget(mExportPdfButton);
    root->addLayout(toolbar);

    auto *splitter = new QSplitter(this);
    mTopics = new QListWidget(splitter);
    mTopics->setMinimumWidth(235);
    mBrowser = new QTextBrowser(splitter);
    mBrowser->setOpenExternalLinks(false);
    splitter->addWidget(mTopics);
    splitter->addWidget(mBrowser);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    root->addWidget(splitter, 1);

    connect(mTopics, &QListWidget::currentRowChanged,
            this, [this](int row) {
                loadTopic(row);
                const bool teacher = mUser.role == UserRole::Teacher;
                mExportButton->setEnabled(teacher && row >= 0);
                mExportPdfButton->setEnabled(teacher && row >= 0);
            });
    connect(mImportButton, &QPushButton::clicked,
            this, [this] { importLesson(); });
    connect(mImportPdfButton, &QPushButton::clicked,
            this, [this] { importPdfLesson(); });
    connect(mEditButton, &QPushButton::clicked, this, [this] { editLesson(); });

    connect(mTopics, &QListWidget::currentRowChanged,
            this, [this](int row) {
                loadTopic(row);
                const bool teacher = mUser.role == UserRole::Teacher;
                mExportButton->setEnabled(teacher && row >= 0);
                mExportPdfButton->setEnabled(teacher && row >= 0);
                mEditButton->setEnabled(teacher && row >= 0);
            });
    connect(mExportButton, &QPushButton::clicked,
            this, [this] { exportLesson(); });
    connect(mExportPdfButton, &QPushButton::clicked,
            this, [this] { exportPdfLesson(); });
    refresh();
}

void TheoryPage::refresh() {
    const auto failRefresh = [this](const QString &message) {
        mFeedback->setObjectName(QString("errorLabel"));
        mFeedback->setText(message);
        mTopics->clear();
        mLessons.clear();
        mBrowser->clear();
        mExportButton->setEnabled(false);
        mEditButton->setEnabled(false);
        mExportPdfButton->setEnabled(false);
    };
    QString error;
    if (!mRepository.ensureBuiltInLessons(error)) {
        failRefresh(QString("Не удалось подготовить лекции: %1").arg(error));
        return;
    }
    mLessons = mRepository.list(error);
    if (!error.isEmpty()) {
        failRefresh(QString("Не удалось загрузить лекции: %1").arg(error));
        return;
    }
    mFeedback->setObjectName(QString("hint"));
    mFeedback->clear();
    mTopics->clear();
    for (const LessonRecord &lesson : mLessons) {
        mTopics->addItem(lesson.title);
    }
    if (!mLessons.empty()) {
        mTopics->setCurrentRow(0);
    } else {
        mBrowser->clear();
        mExportButton->setEnabled(false);
        mExportPdfButton->setEnabled(false);
    }
}

void TheoryPage::loadTopic(int row)
{
    if (row < 0 || row >= static_cast<int>(mLessons.size())) {
        mBrowser->clear();
        return;
    }
    mBrowser->setMarkdown(mLessons.at(static_cast<size_t>(row)).markdown);
}

void TheoryPage::importLesson()
{
    if (mUser.role != UserRole::Teacher) {
        return;
    }
    const QString path = chooseMarkdownFile(
        QString("Импорт лекции"), QString(), false);
    if (path.isEmpty()) {
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, QString("Импорт лекции"), file.errorString());
        return;
    }
    const QByteArray bytes = file.read(maximumLectureBytes + 1);
    if (file.error() != QFileDevice::NoError) {
        QMessageBox::warning(this, QString("Импорт лекции"), file.errorString());
        return;
    }
    if (bytes.isEmpty() || bytes.size() > maximumLectureBytes) {
        QMessageBox::warning(this, QString("Импорт лекции"),
                             QString("Файл должен быть непустым и не превышать 1 МиБ."));
        return;
    }
    const QString markdown = QString::fromUtf8(bytes.constData(), bytes.size());
    if (markdown.toUtf8() != bytes || bytes.contains('\0')) {
        QMessageBox::warning(this, QString("Импорт лекции"),
                             QString("Файл должен содержать корректный текст UTF-8."));
        return;
    }

    const QString title = QFileInfo(path).completeBaseName().trimmed();
    const QString importError = mRepository.addImported(title, markdown, mUser.id);
    if (!importError.isEmpty()) {
        QMessageBox::warning(this, QString("Импорт лекции"), importError);
        return;
    }
    refresh();
    for (int row = mTopics->count() - 1; row >= 0; --row) {
        if (mTopics->item(row)->text() == title) {
            mTopics->setCurrentRow(row);
            break;
        }
    }
    QMessageBox::information(this, QString("Импорт лекции"),
                             QString("Лекция импортирована и доступна учебной группе."));
}

void TheoryPage::editLesson()
{
    if (mUser.role != UserRole::Teacher) {
        return;
    }
    const int row = mTopics->currentRow();
    if (row < 0 || row >= static_cast<int>(mLessons.size())) {
        QMessageBox::information(this, QString("Редактирование лекции"),
                                 QString("Сначала выберите лекцию."));
        return;
    }

    const LessonRecord &lesson = mLessons.at(static_cast<size_t>(row));
    LessonEditorDialog dialog(lesson.title, lesson.markdown, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const QString error = mRepository.updateLesson(lesson.id, dialog.lessonTitle(),
                                                   dialog.markdown(), mUser.id);
    if (!error.isEmpty()) {
        QMessageBox::warning(this, QString("Редактирование лекции"), error);
        return;
    }

    const QString title = dialog.lessonTitle();
    refresh();
    for (int index = 0; index < mTopics->count(); ++index) {
        if (mTopics->item(index)->text() == title) {
            mTopics->setCurrentRow(index);
            break;
        }
    }
    QMessageBox::information(this, QString("Редактирование лекции"),
                             QString("Изменения сохранены и доступны учебной группе."));
}

void TheoryPage::exportLesson(){

    if (mUser.role != UserRole::Teacher) {
        return;
    }
    const int row = mTopics->currentRow();
    if (row < 0 || row >= static_cast<int>(mLessons.size())) {
        QMessageBox::information(this, QString("Экспорт лекции"),
                                 QString("Сначала выберите лекцию."));
        return;
    }

    const LessonRecord &lesson = mLessons.at(static_cast<size_t>(row));
    QString path = chooseMarkdownFile(
        QString("Экспорт лекции"), suggestedMarkdownFileName(lesson.title), true);
    if (path.isEmpty()) {
        return;
    }
    if (QFileInfo(path).suffix().isEmpty()) {
        path += QString(".md");
    }

    QSaveFile file(path);
    const QByteArray bytes = lesson.markdown.toUtf8();
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, QString("Экспорт лекции"), file.errorString());
        return;
    }
    if (file.write(bytes) != bytes.size() || !file.commit()) {
        const QString error = file.errorString();
        file.cancelWriting();
        QMessageBox::warning(this, QString("Экспорт лекции"), error);
        return;
    }
    QMessageBox::information(this, QString("Экспорт лекции"),
                             QString("Лекция сохранена в файл:\n%1").arg(path));
}

void TheoryPage::importPdfLesson() {
    if (mUser.role != UserRole::Teacher) {
        return;
    }
#ifndef CRYPTOMATH_HAS_PDF
    QMessageBox::information(
        this, QString("Импорт PDF"),
        QString("Эта сборка выполнена без модуля Qt PDF, поэтому импорт PDF недоступен.\n"
                "Установите компонент Qt PDF (CMake: Qt6::Pdf) или сохраните текст лекции в .md."));
    return;
#else
    const QString path = choosePdfFile(
        QString("Импорт лекции из PDF"), QString(), false);
    if (path.isEmpty()) {
        return;
    }

    QString error;
    const QString text = textFromPdf(path, error);
    if (!error.isEmpty()) {
        QMessageBox::warning(this, QString("Импорт PDF"), error);
        return;
    }
    if (text.trimmed().isEmpty()) {
        QMessageBox::warning(
            this, QString("Импорт PDF"),
            QString("В PDF нет текстового слоя: вероятно, страницы — сканированные "
                    "изображения. Такой файл нельзя превратить в лекцию."));
        return;
    }

    const QString title = QFileInfo(path).completeBaseName().trimmed();
    const QString markdown = markdownFromPdfText(title, text);
    if (markdown.toUtf8().size() > maximumLectureBytes) {
        QMessageBox::warning(this, QString("Импорт PDF"),
                             QString("Текст лекции превышает 1 МиБ. "
                                     "Разделите PDF на несколько частей."));
        return;
    }

    const QString importError = mRepository.addImported(title, markdown, mUser.id);
    if (!importError.isEmpty()) {
        QMessageBox::warning(this, QString("Импорт PDF"), importError);
        return;
    }
    refresh();
    for (int row = mTopics->count() - 1; row >= 0; --row) {
        if (mTopics->item(row)->text() == title) {
            mTopics->setCurrentRow(row);
            break;
        }
    }
    QMessageBox::information(
        this, QString("Импорт PDF"),
        QString("Текст лекции извлечён из PDF и добавлен в библиотеку. "
                "Проверьте разметку и при необходимости отредактируйте .md."));
#endif
}

void TheoryPage::exportPdfLesson() {
    if (mUser.role != UserRole::Teacher) {
        return;
    }
    const int row = mTopics->currentRow();
    if (row < 0 || row >= static_cast<int>(mLessons.size())) {
        QMessageBox::information(this, QString("Экспорт в PDF"),
                                 QString("Сначала выберите лекцию."));
        return;
    }

    const LessonRecord &lesson = mLessons.at(static_cast<size_t>(row));
    QString path = choosePdfFile(QString("Экспорт лекции в PDF"),
                                 suggestedPdfFileName(lesson.title), true);
    if (path.isEmpty()) {
        return;
    }
    if (QFileInfo(path).suffix().isEmpty()) {
        path += QString(".pdf");
    }

    QString error;
    if (!exportPdf(lesson, path, error)) {
        QMessageBox::warning(this, QString("Экспорт в PDF"), error);
        return;
    }
    QMessageBox::information(this, QString("Экспорт в PDF"),
                             QString("Лекция сохранена в PDF:\n%1").arg(path));
}

bool TheoryPage::exportPdf(const LessonRecord &lesson, const QString &path, QString &error) {
    error.clear();

    QPdfWriter writer(path);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageMargins(QMarginsF(18.0, 18.0, 15.0, 18.0), QPageLayout::Millimeter);
    writer.setResolution(300);
    writer.setTitle(lesson.title);
    writer.setCreator(QString("CryptoMath Educator"));

    QTextDocument document;
    document.setDefaultFont(font());
    document.setMarkdown(lesson.markdown, QTextDocument::MarkdownDialectGitHub);
    document.print(&writer);

    QFile check(path);
    if (!check.open(QIODevice::ReadOnly) || check.size() == 0) {
        error = QString("Не удалось сохранить PDF в файл:\n%1").arg(path);
        return false;
    }
    return true;
}

QString TheoryPage::chooseMarkdownFile(const QString &title, const QString &defaultName,
                                       bool forSaving) {

    const QString dialogTitle = QString("%1 Markdown").arg(title);
    QString path;
    if (forSaving) {
        path = QFileDialog::getSaveFileName(this, dialogTitle, defaultName,
                                            QString("Markdown (*.md)"));
    } else {
        path = QFileDialog::getOpenFileName(this, dialogTitle, QString(),
                                            QString("Markdown (*.md)"));
    }
    if (path.isEmpty()) {
        return QString();
    }
    const QString suffix = QFileInfo(path).suffix();
    if (!suffix.isEmpty() && suffix.compare(QString("md"), Qt::CaseInsensitive) != 0) {
        QString advice = QString("Выберите файл с расширением .md.");
        if (forSaving) {
            advice = QString("Укажите для файла расширение .md.");
        }
        QMessageBox::warning(this, title, advice);
        return QString();
    }
    return path;
}

QString TheoryPage::choosePdfFile(const QString &title, const QString &defaultName,
                                  bool forSaving) {

    const QString dialogTitle = QString("%1 PDF").arg(title);
    QString path;
    if (forSaving) {
        path = QFileDialog::getSaveFileName(this, dialogTitle, defaultName,
                                            QString("PDF (*.pdf)"));
    } else {
        path = QFileDialog::getOpenFileName(this, dialogTitle, QString(),
                                            QString("PDF (*.pdf)"));
    }
    if (path.isEmpty()) {
        return QString();
    }
    const QString suffix = QFileInfo(path).suffix();
    if (!suffix.isEmpty() && suffix.compare(QString("pdf"), Qt::CaseInsensitive) != 0) {
        QString advice = QString("Выберите файл с расширением .pdf.");
        if (forSaving) {
            advice = QString("Укажите для файла расширение .pdf.");
        }
        QMessageBox::warning(this, title, advice);
        return QString();
    }
    return path;
}