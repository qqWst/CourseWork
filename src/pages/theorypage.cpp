#include "pages/theorypage.h"

#ifdef CRYPTOMATH_HAS_PDF
#  include <QPdfDocument>
#endif

#include <QAction>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMarginsF>
#include <QMenu>
#include <QMessageBox>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QPoint>
#include <QProcess>
#include <QPushButton>
#include <QSplitter>
#include <QStandardPaths>
#include <QStringList>
#include <QTextBrowser>
#include <QTextDocument>
#include <QVBoxLayout>

#include <cstddef>

using namespace std;

namespace {

constexpr qsizetype maximumLectureBytes = 1024 * 1024;

bool pdfImportAvailable()
{
#ifdef CRYPTOMATH_HAS_PDF
    return true;
#else
    return !QStandardPaths::findExecutable(QString("pdftotext")).isEmpty();
#endif
}

QString suggestedPdfFileName(const QString &title) {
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
    if (QFileInfo(name).suffix().compare(QString("pdf"), Qt::CaseInsensitive) != 0) {
        if (!QFileInfo(name).suffix().isEmpty()) {
            name = QFileInfo(name).completeBaseName();
        }
        name += QString(".pdf");
    }
    return name;
}

QString htmlFromPdfText(const QString &title, const QString &text) {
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

    QString html = QString("<h1>%1</h1>").arg(title.toHtmlEscaped());
    for (const QString &paragraph : paragraphs) {
        html += QString("<p>%1</p>").arg(paragraph.toHtmlEscaped());
    }
    return html;
}

QString textFromPdf(const QString &path, QString &error) {
    error.clear();

#ifdef CRYPTOMATH_HAS_PDF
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
#else
    if (!pdfImportAvailable()) {
        error = QString(
            "Импорт PDF недоступен: сборка выполнена без модуля Qt PDF, "
            "а утилита pdftotext не найдена.\n\n"
            "Вариант 1: установите модуль Qt PDF (MaintenanceTool → Additional Libraries).\n"
            "Вариант 2: установите poppler-utils (sudo apt install poppler-utils).");
        return QString();
    }

    QProcess process;
    process.start(QString("pdftotext"), {QString("-layout"), path, QString("-")});
    if (!process.waitForStarted(5000)) {
        error = QString("Не удалось запустить pdftotext: %1").arg(process.errorString());
        return QString();
    }
    if (!process.waitForFinished(60000)) {
        process.kill();
        error = QString("pdftotext не успел обработать файл за 60 секунд.");
        return QString();
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        error = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
        if (error.isEmpty()) {
            error = QString("pdftotext не смог прочитать файл.");
        }
        return QString();
    }
    return QString::fromUtf8(process.readAllStandardOutput());
#endif
}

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

    const bool isTeacher = mUser.role == UserRole::Teacher;

    mDeleteButton = new QPushButton(QString("Удалить лекцию"), this);
    mDeleteButton->setObjectName(QString("primaryButton"));
    mImportButton = new QPushButton(QString("Импортировать PDF…"), this);
    mImportButton->setObjectName(QString("primaryButton"));
    mExportButton = new QPushButton(QString("Экспортировать PDF…"), this);
    mExportButton->setObjectName(QString("primaryButton"));

    mDeleteButton->setVisible(isTeacher);
    mImportButton->setVisible(isTeacher);
    mExportButton->setVisible(isTeacher);
    mDeleteButton->setEnabled(false);
    mExportButton->setEnabled(false);
    mDeleteButton->setToolTip(QString(
        "Удалить можно только импортированные лекции. Встроенные лекции "
        "восстанавливаются из ресурсов при каждом запуске."));

    mImportButton->setToolTip(pdfImportAvailable()
        ? QString("Текст из PDF будет извлечён в новую лекцию, "
                  "форматирование можно поправить в редакторе.")
        : QString("Модуль Qt PDF не подключён и pdftotext не найден — "
                  "подробности появятся при нажатии."));

    toolbar->addWidget(mFeedback, 1);
    toolbar->addWidget(mImportButton);
    toolbar->addWidget(mExportButton);
    toolbar->addWidget(mDeleteButton);
    root->addLayout(toolbar);

    auto *splitter = new QSplitter(this);
    mTopics = new QListWidget(splitter);
    mTopics->setMinimumWidth(280);
    mTopics->setWordWrap(false);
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
                const bool valid = row >= 0 && row < static_cast<int>(mLessons.size());
                mExportButton->setEnabled(teacher && valid);
                mDeleteButton->setEnabled(teacher && valid && !mLessons.at(
                    static_cast<size_t>(row)).builtIn);
            });
    connect(mImportButton, &QPushButton::clicked,
            this, [this] { importPdfLesson(); });
    connect(mExportButton, &QPushButton::clicked,
            this, [this] { exportPdfLesson(); });
    connect(mDeleteButton, &QPushButton::clicked,
            this, [this] { deleteLesson(); });

    connect(mTopics, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *) {
        if (mUser.role == UserRole::Teacher) {
            editLesson();
        }
    });
    mTopics->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(mTopics, &QListWidget::customContextMenuRequested,
            this, [this](const QPoint &point) {
                if (mUser.role != UserRole::Teacher) {
                    return;
                }
                QListWidgetItem *item = mTopics->itemAt(point);
                if (!item) {
                    return;
                }
                mTopics->setCurrentItem(item);

                const int row = mTopics->row(item);
                const bool builtIn = row < 0 || row >= static_cast<int>(mLessons.size())
                    || mLessons.at(static_cast<size_t>(row)).builtIn;

                QMenu menu(this);
                menu.addAction(QString("Редактировать лекцию…"), this, [this] { editLesson(); });
                menu.addAction(QString("Экспортировать в PDF…"), this,
                               [this] { exportPdfLesson(); });
                QAction *removeAction = menu.addAction(
                    QString("Удалить лекцию…"), this, [this] { deleteLesson(); });
                removeAction->setEnabled(!builtIn);
                menu.exec(mTopics->viewport()->mapToGlobal(point));
            });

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
        mDeleteButton->setEnabled(false);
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
    mFeedback->setText(mUser.role == UserRole::Teacher
        ? QString("Двойной клик по лекции открывает редактор.")
        : QString());
    mTopics->clear();
    for (const LessonRecord &lesson : mLessons) {
        mTopics->addItem(lesson.title);
    }
    if (!mLessons.empty()) {
        mTopics->setCurrentRow(0);
    } else {
        mBrowser->clear();
        mExportButton->setEnabled(false);
    }
    mDeleteButton->setEnabled(false);
}

void TheoryPage::loadTopic(int row)
{
    if (row < 0 || row >= static_cast<int>(mLessons.size())) {
        mBrowser->clear();
        return;
    }
    mBrowser->setHtml(mLessons.at(static_cast<size_t>(row)).html);
}

void TheoryPage::importPdfLesson()
{
    if (mUser.role != UserRole::Teacher) {
        return;
    }

    const QString path = choosePdfFile(QString("Импорт лекции из PDF"), QString(), false);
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
    const QString html = htmlFromPdfText(title, text);
    if (html.toUtf8().size() > maximumLectureBytes) {
        QMessageBox::warning(this, QString("Импорт PDF"),
                             QString("Текст лекции превышает 1 МиБ. "
                                     "Разделите PDF на несколько частей."));
        return;
    }

    const QString importError = mRepository.addImported(title, html, mUser.id);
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
                "Форматирование можно поправить в редакторе (двойной клик по лекции)."));
}

void TheoryPage::exportPdfLesson()
{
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
    document.setHtml(lesson.html);
    document.print(&writer);

    QFile check(path);
    if (!check.open(QIODevice::ReadOnly) || check.size() == 0) {
        error = QString("Не удалось сохранить PDF в файл:\n%1").arg(path);
        return false;
    }
    return true;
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
    LessonEditorDialog dialog(lesson.title, lesson.html, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const QString error = mRepository.updateLesson(lesson.id, dialog.lessonTitle(),
                                                   dialog.html(), mUser.id);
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

void TheoryPage::deleteLesson()
{
    if (mUser.role != UserRole::Teacher) {
        return;
    }
    const int row = mTopics->currentRow();
    if (row < 0 || row >= static_cast<int>(mLessons.size())) {
        QMessageBox::information(this, QString("Удаление лекции"),
                                 QString("Сначала выберите лекцию."));
        return;
    }

    const LessonRecord lesson = mLessons.at(static_cast<size_t>(row));
    if (lesson.builtIn) {
        QMessageBox::information(
            this, QString("Удаление лекции"),
            QString("Встроенную лекцию «%1» удалить нельзя: она восстанавливается "
                    "из ресурсов при каждом запуске.\n"
                    "Её текст можно изменить в редакторе — двойной клик по названию.")
                .arg(lesson.title));
        return;
    }

    const auto answer = QMessageBox::question(
        this, QString("Удаление лекции"),
        QString("Удалить лекцию «%1»?\n\nДействие необратимо: текст будет удалён "
                "из базы данных и станет недоступен учебной группе.").arg(lesson.title),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }

    const QString error = mRepository.removeLesson(lesson.id, mUser.id);
    if (!error.isEmpty()) {
        QMessageBox::warning(this, QString("Удаление лекции"), error);
        return;
    }

    refresh();
    QMessageBox::information(this, QString("Удаление лекции"),
                             QString("Лекция «%1» удалена.").arg(lesson.title));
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