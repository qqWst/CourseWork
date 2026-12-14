#include "pages/taskspage.h"

#include "exportservice.h"
#include "taskdialog.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QStyle>
#include <QStringList>
#include <QRegularExpressionValidator>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include <algorithm>
#include <string>

using namespace std;

namespace {
QString algorithmName(CryptoMath::Algorithm algorithm)
{
    return QString::fromUtf8(CryptoMath::algorithmLabel(algorithm).c_str());
}

QString operandSummary(const TaskRecord &task)
{
    switch (task.algorithm) {
    case CryptoMath::Algorithm::Euclid:
        return QStringLiteral("A = %1, B = %2").arg(task.a).arg(task.b);
    case CryptoMath::Algorithm::ModularInverse:
        return QStringLiteral("A = %1, N = %2").arg(task.a).arg(task.n);
    case CryptoMath::Algorithm::ModularPower:
        return QStringLiteral("A = %1, B = %2, N = %3").arg(task.a).arg(task.b).arg(task.n);
    case CryptoMath::Algorithm::EulerTotient:
        return QStringLiteral("N = %1").arg(task.n);
    }
    return {};
}

void fillTaskTable(QTableWidget *table, const vector<TaskRecord> &tasks)
{
    table->setRowCount(static_cast<int>(tasks.size()));
    for (int row = 0; row < static_cast<int>(tasks.size()); ++row) {
        const TaskRecord &task = tasks.at(static_cast<size_t>(row));
        auto *numberItem = new QTableWidgetItem(QString::number(row + 1));
        numberItem->setData(Qt::UserRole, task.id);
        numberItem->setTextAlignment(Qt::AlignCenter);
        table->setItem(row, 0, numberItem);
        table->setItem(row, 1, new QTableWidgetItem(task.title));
        table->setItem(row, 2, new QTableWidgetItem(algorithmName(task.algorithm)));
        table->setItem(row, 3, new QTableWidgetItem(operandSummary(task)));
        auto *answerItem = new QTableWidgetItem(QString::number(task.expectedResult));
        answerItem->setTextAlignment(Qt::AlignCenter);
        table->setItem(row, 4, answerItem);
        auto *statusItem = new QTableWidgetItem(task.solved ? QStringLiteral("Решено")
                                                            : QStringLiteral("Не решено"));
        statusItem->setTextAlignment(Qt::AlignCenter);
        table->setItem(row, 5, statusItem);
    }
}

bool chooseAlgorithm(QWidget *parent, CryptoMath::Algorithm &algorithm)
{
    QStringList labels;
    for (const auto &entry : CryptoMath::algorithmCatalog()) {
        labels << QString::fromUtf8(entry.second.label.c_str());
    }
    bool accepted = false;
    const QString selected = QInputDialog::getItem(
        parent, QStringLiteral("Выборка заданий"),
        QStringLiteral("Выберите алгоритм для второго файла:"), labels, 0, false, &accepted);
    if (!accepted) {
        return false;
    }
    for (const auto &entry : CryptoMath::algorithmCatalog()) {
        if (selected == QString::fromUtf8(entry.second.label.c_str())) {
            algorithm = entry.first;
            return true;
        }
    }
    return false;
}

QTableWidget *makePreviewTable(QWidget *parent)
{
    auto *table = new QTableWidget(parent);
    table->setColumnCount(6);
    table->setHorizontalHeaderLabels({QStringLiteral("№ п/п"), QStringLiteral("Название"),
                                      QStringLiteral("Алгоритм"), QStringLiteral("Входные данные"),
                                      QStringLiteral("Ответ"), QStringLiteral("Статус")});
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(false);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    return table;
}
}

TasksPage::TasksPage(qint64 userId, DataChangedCallback dataChanged, QWidget *parent)
    : QWidget(parent), m_userId(userId), m_dataChanged(::move(dataChanged))
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(10);

    auto *filterBar = new QWidget(this);
    auto *filterLayout = new QHBoxLayout(filterBar);
    filterLayout->setContentsMargins(0, 0, 0, 0);
    filterLayout->setSpacing(8);

    m_idSearch = new QLineEdit(filterBar);
    m_idSearch->setPlaceholderText(QStringLiteral("Поиск по ID"));
    m_idSearch->setMaxLength(19);
    m_idSearch->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("[0-9]{0,19}")), m_idSearch));
    m_algorithmFilter = new QComboBox(filterBar);
    m_algorithmFilter->addItem(QStringLiteral("Все алгоритмы"), QString());
    for (const auto &entry : CryptoMath::algorithmCatalog()) {
        m_algorithmFilter->addItem(QString::fromUtf8(entry.second.label.c_str()),
                                   QString::fromStdString(entry.second.key));
    }
    m_statusFilter = new QComboBox(filterBar);
    m_statusFilter->addItem(QStringLiteral("Любой статус"), -1);
    m_statusFilter->addItem(QStringLiteral("Не решено"), 0);
    m_statusFilter->addItem(QStringLiteral("Решено"), 1);

    m_sortField = new QComboBox(filterBar);
    m_sortField->addItem(QStringLiteral("По ID"), static_cast<int>(TaskSortField::Id));
    m_sortField->addItem(QStringLiteral("По названию"), static_cast<int>(TaskSortField::Title));
    m_sortField->addItem(QStringLiteral("По алгоритму"), static_cast<int>(TaskSortField::Algorithm));
    m_sortField->addItem(QStringLiteral("По операнду A"), static_cast<int>(TaskSortField::OperandA));
    m_sortField->addItem(QStringLiteral("По операнду B"), static_cast<int>(TaskSortField::OperandB));
    m_sortField->addItem(QStringLiteral("По модулю N"), static_cast<int>(TaskSortField::Modulus));
    m_sortField->addItem(QStringLiteral("По ответу"), static_cast<int>(TaskSortField::ExpectedResult));
    m_sortField->addItem(QStringLiteral("По статусу"), static_cast<int>(TaskSortField::Status));
    m_ascending = new QCheckBox(QStringLiteral("По возрастанию"), filterBar);
    m_ascending->setChecked(true);

    auto *applyButton = new QPushButton(QStringLiteral("Применить"), filterBar);
    auto *resetButton = new QPushButton(QStringLiteral("Сбросить"), filterBar);
    filterLayout->addWidget(m_idSearch, 1);
    filterLayout->addWidget(m_algorithmFilter);
    filterLayout->addWidget(m_statusFilter);
    filterLayout->addWidget(m_sortField);
    filterLayout->addWidget(m_ascending);
    filterLayout->addWidget(applyButton);
    filterLayout->addWidget(resetButton);
    root->addWidget(filterBar);

    m_table = makePreviewTable(this);
    root->addWidget(m_table, 1);

    m_feedback = new QLabel(this);
    m_feedback->setObjectName(QStringLiteral("hint"));
    m_feedback->setWordWrap(true);
    root->addWidget(m_feedback);

    auto *actions = new QHBoxLayout;
    auto *addButton = new QPushButton(QStringLiteral("＋ Новое задание"), this);
    addButton->setObjectName(QStringLiteral("primaryButton"));
    m_editButton = new QPushButton(QStringLiteral("Изменить"), this);
    m_editButton->setObjectName(QStringLiteral("secondaryButton"));
    m_deleteButton = new QPushButton(QStringLiteral("Удалить"), this);
    m_deleteButton->setObjectName(QStringLiteral("dangerButton"));
    auto *exportButton = new QPushButton(QStringLiteral("Создать второй файл…"), this);
    exportButton->setObjectName(QStringLiteral("secondaryButton"));
    auto *viewButton = new QPushButton(QStringLiteral("Просмотреть второй файл"), this);
    viewButton->setObjectName(QStringLiteral("secondaryButton"));
    actions->addWidget(addButton);
    actions->addWidget(m_editButton);
    actions->addWidget(m_deleteButton);
    actions->addStretch();
    actions->addWidget(exportButton);
    actions->addWidget(viewButton);
    root->insertLayout(0, actions);

    connect(applyButton, &QPushButton::clicked, this, [this] { applyFilters(); });
    connect(m_idSearch, &QLineEdit::returnPressed, this, [this] { applyFilters(); });
    connect(resetButton, &QPushButton::clicked, this, [this] {
        m_idSearch->clear();
        m_algorithmFilter->setCurrentIndex(0);
        m_statusFilter->setCurrentIndex(0);
        m_sortField->setCurrentIndex(0);
        m_ascending->setChecked(true);
        applyFilters();
    });
    connect(addButton, &QPushButton::clicked, this, [this] { createTask(); });
    connect(m_editButton, &QPushButton::clicked, this, [this] { editTask(); });
    connect(m_deleteButton, &QPushButton::clicked, this, [this] { deleteTask(); });
    connect(exportButton, &QPushButton::clicked, this, [this] { exportByAlgorithm(); });
    connect(viewButton, &QPushButton::clicked, this, [this] { viewSecondFile(); });
    connect(m_table, &QTableWidget::itemSelectionChanged, this, [this] {
        const bool selected = selectedTaskId() > 0;
        m_editButton->setEnabled(selected);
        m_deleteButton->setEnabled(selected);
    });
    connect(m_table, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { editTask(); });

    m_editButton->setEnabled(false);
    m_deleteButton->setEnabled(false);
    refresh();
}

void TasksPage::refresh()
{
    applyFilters();
}

void TasksPage::applyFilters()
{
    TaskFilter filter;
    const QString idText = m_idSearch->text().trimmed();
    if (!idText.isEmpty()) {
        bool ok = false;
        const qint64 id = idText.toLongLong(&ok);
        if (!ok || id <= 0) {
            m_tasks.clear();
            m_table->setRowCount(0);
            m_editButton->setEnabled(false);
            m_deleteButton->setEnabled(false);
            m_feedback->setObjectName(QStringLiteral("warningLabel"));
            m_feedback->setText(QStringLiteral("Введите корректный положительный ID."));
            m_feedback->style()->unpolish(m_feedback);
            m_feedback->style()->polish(m_feedback);
            return;
        }
        filter.id = id;
    }

    if (m_algorithmFilter->currentIndex() > 0) {
        CryptoMath::Algorithm algorithm = CryptoMath::Algorithm::Euclid;
        if (CryptoMath::algorithmFromKey(m_algorithmFilter->currentData().toString().toStdString(), algorithm)) {
            filter.algorithm = algorithm;
        }
    }
    bool statusOk = false;
    const int status = m_statusFilter->currentData().toInt(&statusOk);
    if (statusOk && status >= 0) {
        filter.solved = status == 1;
    }
    filter.sortField = static_cast<TaskSortField>(m_sortField->currentData().toInt());
    filter.ascending = m_ascending->isChecked();

    QString error;
    m_tasks = m_repository.listForUser(m_userId, filter, error);
    if (!error.isEmpty()) {
        m_tasks.clear();
        m_table->setRowCount(0);
        m_editButton->setEnabled(false);
        m_deleteButton->setEnabled(false);
        m_feedback->setObjectName(QStringLiteral("errorLabel"));
        m_feedback->setText(QStringLiteral("Не удалось прочитать задания: %1").arg(error));
        m_feedback->style()->unpolish(m_feedback);
        m_feedback->style()->polish(m_feedback);
        return;
    }

    fillTaskTable(m_table, m_tasks);
    if (m_tasks.empty()) {
        m_feedback->setObjectName(QStringLiteral("hint"));
        m_feedback->setText(idText.isEmpty()
                                ? QStringLiteral("Пока нет заданий по выбранным условиям. Создайте первую карточку или сбросьте фильтры.")
                                : QStringLiteral("По этому ID задания не найдены."));
    } else {
        m_feedback->setObjectName(QStringLiteral("hint"));
        m_feedback->setText(QStringLiteral("Найдено заданий: %1").arg(static_cast<qulonglong>(m_tasks.size())));
    }
    m_feedback->style()->unpolish(m_feedback);
    m_feedback->style()->polish(m_feedback);
    m_editButton->setEnabled(false);
    m_deleteButton->setEnabled(false);
}

qint64 TasksPage::selectedTaskId() const
{
    const int row = m_table->currentRow();
    if (row < 0 || !m_table->item(row, 0)) {
        return 0;
    }
    return m_table->item(row, 0)->data(Qt::UserRole).toLongLong();
}

const TaskRecord *TasksPage::findTask(qint64 taskId) const
{
    const auto it = find_if(m_tasks.begin(), m_tasks.end(), [taskId](const TaskRecord &task) {
        return task.id == taskId;
    });
    return it == m_tasks.end() ? nullptr : &*it;
}

void TasksPage::createTask()
{
    TaskDialog dialog(nullptr, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    TaskRecord task = dialog.task();
    QString error;
    if (!m_repository.create(m_userId, task, error)) {
        QMessageBox::warning(this, QStringLiteral("Не удалось создать задание"), error);
        return;
    }
    QMessageBox::information(this, QStringLiteral("Задание создано"),
                             QStringLiteral("Карточка сохранена в PostgreSQL. Эталонный ответ рассчитан автоматически."));
    applyFilters();
    if (m_dataChanged) m_dataChanged();
}

void TasksPage::editTask()
{
    const TaskRecord *selected = findTask(selectedTaskId());
    if (!selected) {
        QMessageBox::information(this, QStringLiteral("Выберите задание"),
                                 QStringLiteral("Сначала выберите строку таблицы."));
        return;
    }
    const TaskRecord original = *selected;
    TaskDialog dialog(&original, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    TaskRecord updated = dialog.task();
    QString error;
    if (!m_repository.update(m_userId, updated, error)) {
        QMessageBox::warning(this, QStringLiteral("Не удалось изменить задание"), error);
        return;
    }
    QMessageBox::information(this, QStringLiteral("Изменения сохранены"),
                             QStringLiteral("Эталонный ответ пересчитан. Статус решения сброшен на «Не решено»."));
    applyFilters();
    if (m_dataChanged) m_dataChanged();
}

void TasksPage::deleteTask()
{
    const qint64 id = selectedTaskId();
    const TaskRecord *selected = findTask(id);
    if (!selected) {
        QMessageBox::information(this, QStringLiteral("Выберите задание"),
                                 QStringLiteral("Сначала выберите строку таблицы."));
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("Удаление задания"),
            QStringLiteral("Удалить «%1» (ID %2)? История попыток этой карточки также будет удалена.")
                .arg(selected->title).arg(id),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    QString error;
    if (!m_repository.remove(m_userId, id, error)) {
        QMessageBox::warning(this, QStringLiteral("Не удалось удалить задание"), error);
        return;
    }
    applyFilters();
    if (m_dataChanged) m_dataChanged();
}

void TasksPage::exportByAlgorithm()
{
    CryptoMath::Algorithm algorithm = CryptoMath::Algorithm::Euclid;
    if (!chooseAlgorithm(this, algorithm)) {
        return;
    }
    TaskFilter filter;
    filter.algorithm = algorithm;
    filter.sortField = TaskSortField::Id;
    QString error;
    const vector<TaskRecord> tasks = m_repository.listForUser(m_userId, filter, error);
    if (!error.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Не удалось сформировать выборку"), error);
        return;
    }
    if (tasks.empty()) {
        QMessageBox::information(this, QStringLiteral("Пустая выборка"),
                                 QStringLiteral("Для выбранного алгоритма нет заданий. Исходная база не изменена."));
        return;
    }

    const QString path = ExportService::filePathFor(algorithm);
    if (!ExportService::writeJson(path, tasks, error)) {
        QMessageBox::warning(this, QStringLiteral("Не удалось записать файл"), error);
        return;
    }
    QMessageBox::information(this, QStringLiteral("Второй файл создан"),
        QStringLiteral("Сохранено записей: %1\nАлгоритм: %2\nФайл: %3\n\nИсходные записи PostgreSQL не изменены.")
            .arg(static_cast<qulonglong>(tasks.size()))
            .arg(algorithmName(algorithm))
            .arg(path));
}

void TasksPage::viewSecondFile()
{
    CryptoMath::Algorithm algorithm = CryptoMath::Algorithm::Euclid;
    if (!chooseAlgorithm(this, algorithm)) {
        return;
    }
    const QString path = ExportService::filePathFor(algorithm);
    vector<TaskRecord> tasks;
    QString error;
    if (!ExportService::readJson(path, tasks, error)) {
        QMessageBox::warning(this, QStringLiteral("Не удалось открыть второй файл"), error);
        return;
    }

    QDialog preview(this);
    preview.setWindowTitle(QStringLiteral("Просмотр выборки — %1").arg(algorithmName(algorithm)));
    preview.setMinimumSize(900, 480);
    auto *layout = new QVBoxLayout(&preview);
    auto *caption = new QLabel(QStringLiteral("Файл: %1\nЗаписей: %2").arg(path).arg(static_cast<qulonglong>(tasks.size())), &preview);
    caption->setObjectName(QStringLiteral("mutedLabel"));
    caption->setWordWrap(true);
    layout->addWidget(caption);
    QTableWidget *table = makePreviewTable(&preview);
    fillTaskTable(table, tasks);
    layout->addWidget(table, 1);
    auto *closeButton = new QPushButton(QStringLiteral("Закрыть"), &preview);
    closeButton->setObjectName(QStringLiteral("secondaryButton"));
    layout->addWidget(closeButton, 0, Qt::AlignRight);
    connect(closeButton, &QPushButton::clicked, &preview, &QDialog::accept);
    preview.exec();
}
