#include "pages/practicepage.h"

#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPushButton>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSplitter>
#include <QStringList>
#include <QTextBrowser>
#include <QVBoxLayout>
#include <QWidget>

#include <string>
#include <utility>

using namespace std;

namespace {
qint64 randomBetween(qint64 minimum, qint64 maximum)
{
    const quint64 range = static_cast<quint64>(maximum - minimum + 1);
    return minimum + static_cast<qint64>(QRandomGenerator::system()->generate64() % range);
}

QString labelFor(CryptoMath::Algorithm algorithm)
{
    return QString::fromUtf8(CryptoMath::algorithmLabel(algorithm).c_str());
}

void applyNumberValidator(QLineEdit *field)
{
    field->setMaxLength(10);
    field->setAlignment(Qt::AlignRight);
    field->setPlaceholderText(QStringLiteral("число"));
    field->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("[0-9]{0,10}")), field));
}

void showSolutionSteps(QTextBrowser *view, const CryptoMath::Solution &solution)
{
    QStringList lines;
    for (const string &step : solution.steps) {
        lines << QString::fromUtf8(step.c_str());
    }
    view->setPlainText(lines.join(QLatin1Char('\n')));
    view->setVisible(true);
}
}

PracticePage::PracticePage(qint64 userId, DataChangedCallback dataChanged, QWidget *parent)
    : QWidget(parent), m_userId(userId), m_dataChanged(::move(dataChanged))
{
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);

    auto *splitter = new QSplitter(this);
    m_topics = new QListWidget(splitter);
    m_topics->setMaximumWidth(280);
    for (const auto &entry : CryptoMath::algorithmCatalog()) {
        m_topics->addItem(QString::fromUtf8(entry.second.label.c_str()));
    }

    auto *work = new QWidget(splitter);
    auto *workLayout = new QVBoxLayout(work);

    m_taskTitle = new QLabel(work);
    m_taskTitle->setObjectName(QStringLiteral("subtitle"));
    m_taskQuestion = new QLabel(work);
    m_taskQuestion->setWordWrap(true);
    m_taskQuestion->setObjectName(QStringLiteral("hint"));
    workLayout->addWidget(m_taskTitle);
    workLayout->addWidget(m_taskQuestion);

    auto *inputBox = new QGroupBox(QStringLiteral("Исходные данные"), work);
    auto *grid = new QGridLayout(inputBox);
    m_labelA = new QLabel(QStringLiteral("Число A"), inputBox);
    m_labelB = new QLabel(QStringLiteral("Число B"), inputBox);
    m_labelN = new QLabel(QStringLiteral("Модуль N"), inputBox);
    m_inputA = new QLineEdit(inputBox);
    m_inputB = new QLineEdit(inputBox);
    m_inputN = new QLineEdit(inputBox);
    applyNumberValidator(m_inputA);
    applyNumberValidator(m_inputB);
    applyNumberValidator(m_inputN);
    grid->addWidget(m_labelA, 0, 0);
    grid->addWidget(m_inputA, 0, 1);
    grid->addWidget(m_labelB, 0, 2);
    grid->addWidget(m_inputB, 0, 3);
    grid->addWidget(m_labelN, 0, 4);
    grid->addWidget(m_inputN, 0, 5);
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(3, 1);
    grid->setColumnStretch(5, 1);

    auto *inputButtons = new QHBoxLayout;
    auto *generateButton = new QPushButton(QStringLiteral("Новый пример"), inputBox);
    m_loadButton = new QPushButton(QStringLiteral("Взять из базы"), inputBox);
    inputButtons->addStretch();
    inputButtons->addWidget(generateButton);
    inputButtons->addWidget(m_loadButton);
    grid->addLayout(inputButtons, 1, 0, 1, 6);

    auto *answerBox = new QGroupBox(QStringLiteral("Ваше решение"), work);
    auto *answerForm = new QFormLayout(answerBox);
    m_workEdit = new QLineEdit(answerBox);
    m_workEdit->setMaxLength(5000);
    m_workEdit->setPlaceholderText(QStringLiteral("Кратко укажите ход решения"));
    m_answerEdit = new QLineEdit(answerBox);
    m_answerEdit->setMaxLength(10);
    m_answerEdit->setPlaceholderText(QStringLiteral("итоговый ответ"));
    applyNumberValidator(m_answerEdit);
    answerForm->addRow(QStringLiteral("Ход решения"), m_workEdit);
    answerForm->addRow(QStringLiteral("Итоговый ответ"), m_answerEdit);

    auto *answerButtons = new QHBoxLayout;
    m_checkButton = new QPushButton(QStringLiteral("Проверить"), answerBox);
    auto *showButton = new QPushButton(QStringLiteral("Эталонный расчёт"), answerBox);
    answerButtons->addWidget(m_checkButton);
    answerButtons->addWidget(showButton);
    answerButtons->addStretch();
    answerForm->addRow(answerButtons);

    m_feedback = new QLabel(answerBox);
    m_feedback->setWordWrap(true);
    m_feedback->setVisible(false);
    answerForm->addRow(m_feedback);

    m_solutionView = new QTextBrowser(work);
    m_solutionView->setReadOnly(true);
    m_solutionView->setPlaceholderText(QStringLiteral("Здесь появится пошаговый расчёт."));
    m_solutionView->setMinimumHeight(130);
    workLayout->addWidget(inputBox);
    workLayout->addWidget(answerBox);
    workLayout->addWidget(m_solutionView, 1);

    splitter->addWidget(m_topics);
    splitter->addWidget(work);
    splitter->setStretchFactor(1, 1);
    layout->addWidget(splitter);

    connect(m_topics, &QListWidget::currentRowChanged,
            this, [this](int row) { selectAlgorithm(row); });
    connect(generateButton, &QPushButton::clicked,
            this, [this] { generateRandomTask(); });
    connect(m_loadButton, &QPushButton::clicked,
            this, [this] { loadSelectedTask(); });
    connect(m_checkButton, &QPushButton::clicked,
            this, [this] { checkAnswer(); });
    connect(m_answerEdit, &QLineEdit::returnPressed,
            this, [this] { checkAnswer(); });
    connect(showButton, &QPushButton::clicked,
            this, [this] { showSolution(); });
    const auto markAsTransient = [this] { m_transientTask = true; };
    connect(m_inputA, &QLineEdit::textEdited, this, markAsTransient);
    connect(m_inputB, &QLineEdit::textEdited, this, markAsTransient);
    connect(m_inputN, &QLineEdit::textEdited, this, markAsTransient);

    m_topics->setCurrentRow(0);
    refreshTasks();
}

void PracticePage::selectAlgorithm(int row)
{
    if (row < 0 || row >= m_topics->count()) {
        return;
    }
    m_selectedAlgorithm = static_cast<CryptoMath::Algorithm>(row);
    setupInputs();

    TaskRecord blankTask;
    blankTask.algorithm = m_selectedAlgorithm;
    m_currentTask = blankTask;
    m_transientTask = true;
    m_taskTitle->setText(labelFor(m_selectedAlgorithm));
    m_taskQuestion->setText(QStringLiteral(
        "Введите исходные данные или нажмите «Новый пример», чтобы получить задание."));
    m_workEdit->clear();
    m_answerEdit->clear();
    m_feedback->clear();
    m_feedback->setVisible(false);
    m_solutionView->clear();
    m_solutionView->setVisible(true);
    m_checkButton->setEnabled(true);

    bool hasMatchingTask = false;
    for (const TaskRecord &task : m_availableTasks) {
        if (task.algorithm == m_selectedAlgorithm) {
            hasMatchingTask = true;
            break;
        }
    }
    m_loadButton->setEnabled(hasMatchingTask);
}

void PracticePage::setupInputs()
{
    const bool needA = m_selectedAlgorithm != CryptoMath::Algorithm::EulerTotient;
    const bool needB = m_selectedAlgorithm == CryptoMath::Algorithm::Euclid
                    || m_selectedAlgorithm == CryptoMath::Algorithm::ModularPower;
    const bool needN = m_selectedAlgorithm != CryptoMath::Algorithm::Euclid;

    m_labelA->setVisible(needA);
    m_inputA->setVisible(needA);
    m_labelB->setVisible(needB);
    m_inputB->setVisible(needB);
    m_labelN->setVisible(needN);
    m_inputN->setVisible(needN);
    m_inputA->setEnabled(needA);
    m_inputB->setEnabled(needB);
    m_inputN->setEnabled(needN);
    if (!needA) m_inputA->clear();
    if (!needB) m_inputB->clear();
    if (!needN) m_inputN->clear();
}

void PracticePage::refreshTasks()
{
    TaskFilter filter;
    filter.sortField = TaskSortField::Id;
    filter.ascending = true;
    QString error;
    m_availableTasks = m_repository.listForUser(m_userId, filter, error);

    if (!error.isEmpty()) {
        m_loadButton->setEnabled(false);
        m_feedback->setText(QStringLiteral("Не удалось загрузить задания: %1").arg(error));
        m_feedback->setStyleSheet(QStringLiteral("color: #b00020;"));
        m_feedback->setVisible(true);
        return;
    }
    m_feedback->clear();
    m_feedback->setVisible(false);
    bool hasMatchingTask = false;
    for (const TaskRecord &task : m_availableTasks) {
        if (task.algorithm == m_selectedAlgorithm) {
            hasMatchingTask = true;
            break;
        }
    }
    m_loadButton->setEnabled(hasMatchingTask);
}

QString PracticePage::taskQuestion(const TaskRecord &task) const
{
    switch (task.algorithm) {
    case CryptoMath::Algorithm::Euclid:
        return QStringLiteral("Вычислите НОД(%1, %2) с помощью последовательных делений с остатком.")
            .arg(task.a).arg(task.b);
    case CryptoMath::Algorithm::ModularInverse:
        return QStringLiteral("Найдите X = %1⁻¹ mod %2, используя расширенный алгоритм Евклида.")
            .arg(task.a).arg(task.n);
    case CryptoMath::Algorithm::ModularPower:
        return QStringLiteral("Вычислите %1^%2 mod %3 методом быстрого возведения в степень.")
            .arg(task.a).arg(task.b).arg(task.n);
    case CryptoMath::Algorithm::EulerTotient:
        return QStringLiteral("Вычислите φ(%1), предварительно разложив число на простые множители.")
            .arg(task.n);
    }
    return {};
}

void PracticePage::loadSelectedTask()
{
    QStringList choices;
    vector<TaskRecord> matchingTasks;
    for (const TaskRecord &task : m_availableTasks) {
        if (task.algorithm != m_selectedAlgorithm) {
            continue;
        }
        matchingTasks.push_back(task);
        choices << QStringLiteral("#%1 · %2 · %3")
                       .arg(task.id).arg(task.title).arg(labelFor(task.algorithm));
    }
    if (choices.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Заданий нет"),
            QStringLiteral("Для выбранного алгоритма пока нет сохранённых заданий."));
        return;
    }

    bool accepted = false;
    const QString selected = QInputDialog::getItem(
        this, QStringLiteral("Выбор задания"), QStringLiteral("Выберите задание из базы:"),
        choices, 0, false, &accepted);
    if (!accepted) {
        return;
    }
    const int index = choices.indexOf(selected);
    if (index >= 0 && index < static_cast<int>(matchingTasks.size())) {
        setCurrentTask(matchingTasks.at(static_cast<size_t>(index)), false);
    }
}

void PracticePage::generateRandomTask()
{
    TaskRecord task;
    task.algorithm = m_selectedAlgorithm;

    switch (task.algorithm) {
    case CryptoMath::Algorithm::Euclid:
        task.a = randomBetween(20, 600);
        task.b = randomBetween(10, 450);
        task.title = QStringLiteral("Случайная тренировка — НОД");
        break;
    case CryptoMath::Algorithm::ModularInverse: {
        const int primes[] = {17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73};
        const qint64 modulus = primes[QRandomGenerator::system()->bounded(15u)];
        task.a = randomBetween(2, modulus - 2);
        task.n = modulus;
        task.title = QStringLiteral("Случайная тренировка — обратный элемент");
        break;
    }
    case CryptoMath::Algorithm::ModularPower:
        task.a = randomBetween(2, 80);
        task.b = randomBetween(3, 20);
        task.n = randomBetween(7, 97);
        task.title = QStringLiteral("Случайная тренировка — степень по модулю");
        break;
    case CryptoMath::Algorithm::EulerTotient:
        task.n = randomBetween(20, 250);
        task.title = QStringLiteral("Случайная тренировка — функция Эйлера");
        break;
    }

    CryptoMath::Solution solution;
    string error;
    if (!CryptoMath::solve(mathInput(task), solution, error)) {
        m_feedback->setText(QString::fromUtf8(error.c_str()));
        m_feedback->setStyleSheet(QStringLiteral("color: #b00020;"));
        m_feedback->setVisible(true);
        return;
    }
    task.expectedResult = solution.answer;
    setCurrentTask(task, true);
}

void PracticePage::setCurrentTask(const TaskRecord &task, bool transient)
{
    m_currentTask = task;
    m_transientTask = transient;
    m_selectedAlgorithm = task.algorithm;
    const bool oldSignalsBlocked = m_topics->blockSignals(true);
    m_topics->setCurrentRow(static_cast<int>(task.algorithm));
    m_topics->blockSignals(oldSignalsBlocked);
    setupInputs();

    m_inputA->setText(task.a == 0 ? QString() : QString::number(task.a));
    m_inputB->setText(task.b == 0 ? QString() : QString::number(task.b));
    m_inputN->setText(task.n == 0 ? QString() : QString::number(task.n));
    m_taskTitle->setText(task.title.isEmpty() ? labelFor(task.algorithm) : task.title);
    m_taskQuestion->setText(taskQuestion(task));
    m_workEdit->clear();
    m_answerEdit->clear();
    m_feedback->clear();
    m_feedback->setVisible(false);
    m_solutionView->clear();
    m_solutionView->setVisible(true);
    m_checkButton->setEnabled(true);

    bool hasMatchingTask = false;
    for (const TaskRecord &available : m_availableTasks) {
        if (available.algorithm == m_selectedAlgorithm) {
            hasMatchingTask = true;
            break;
        }
    }
    m_loadButton->setEnabled(hasMatchingTask);
    m_answerEdit->setFocus();
}

bool PracticePage::readCurrentTask(TaskRecord &task, QString &error) const
{
    error.clear();
    if (!m_currentTask.has_value()) {
        error = QStringLiteral("Сначала выберите алгоритм, загрузите или создайте задание.");
        return false;
    }
    task = *m_currentTask;
    task.algorithm = m_selectedAlgorithm;

    const auto read = [&error](QLineEdit *field, bool required, const QString &name,
                               qint64 &value) {
        if (!required) {
            value = 0;
            return true;
        }
        bool ok = false;
        value = field->text().trimmed().toLongLong(&ok);
        if (!ok) {
            error = QStringLiteral("Заполните поле «%1» целым неотрицательным числом.").arg(name);
            return false;
        }
        return true;
    };

    const bool needA = task.algorithm != CryptoMath::Algorithm::EulerTotient;
    const bool needB = task.algorithm == CryptoMath::Algorithm::Euclid
                    || task.algorithm == CryptoMath::Algorithm::ModularPower;
    const bool needN = task.algorithm != CryptoMath::Algorithm::Euclid;
    return read(m_inputA, needA, QStringLiteral("A"), task.a)
        && read(m_inputB, needB, QStringLiteral("B"), task.b)
        && read(m_inputN, needN, QStringLiteral("N"), task.n);
}

void PracticePage::showSolution()
{
    TaskRecord task;
    QString error;
    if (!readCurrentTask(task, error)) {
        m_feedback->setText(error);
        m_feedback->setStyleSheet(QStringLiteral("color: #b00020;"));
        m_feedback->setVisible(true);
        return;
    }

    CryptoMath::Solution solution;
    string mathError;
    if (!CryptoMath::solve(mathInput(task), solution, mathError)) {
        m_feedback->setText(QString::fromUtf8(mathError.c_str()));
        m_feedback->setStyleSheet(QStringLiteral("color: #b00020;"));
        m_feedback->setVisible(true);
        return;
    }
    m_feedback->clear();
    m_feedback->setVisible(false);
    showSolutionSteps(m_solutionView, solution);
}

void PracticePage::checkAnswer()
{
    TaskRecord task;
    QString error;
    if (!readCurrentTask(task, error)) {
        m_feedback->setText(error);
        m_feedback->setStyleSheet(QStringLiteral("color: #b00020;"));
        m_feedback->setVisible(true);
        return;
    }
    if (m_workEdit->text().trimmed().isEmpty()) {
        m_feedback->setText(QStringLiteral("Кратко укажите ход решения, затем проверьте ответ."));
        m_feedback->setStyleSheet(QStringLiteral("color: #b00020;"));
        m_feedback->setVisible(true);
        m_workEdit->setFocus();
        return;
    }

    bool answerOk = false;
    const qint64 submitted = m_answerEdit->text().trimmed().toLongLong(&answerOk);
    if (!answerOk) {
        m_feedback->setText(QStringLiteral("Введите целый числовой ответ."));
        m_feedback->setStyleSheet(QStringLiteral("color: #b00020;"));
        m_feedback->setVisible(true);
        m_answerEdit->setFocus();
        return;
    }

    CryptoMath::Solution solution;
    string mathError;
    if (!CryptoMath::solve(mathInput(task), solution, mathError)) {
        m_feedback->setText(QString::fromUtf8(mathError.c_str()));
        m_feedback->setStyleSheet(QStringLiteral("color: #b00020;"));
        m_feedback->setVisible(true);
        return;
    }

    const bool correct = submitted == solution.answer;
    m_feedback->setText(correct
        ? QStringLiteral("Верно! Эталонный ответ: %1.").arg(solution.answer)
        : QStringLiteral("Ответ неверен. Эталонный ответ: %1.").arg(solution.answer));
    m_feedback->setStyleSheet(correct
        ? QStringLiteral("color: #1b6b3f;")
        : QStringLiteral("color: #b00020;"));
    m_feedback->setVisible(true);
    showSolutionSteps(m_solutionView, solution);

    if (!m_transientTask && task.id > 0) {
        QString recordError;
        if (!m_repository.recordAttempt(m_userId, task.id, submitted, correct,
                                        m_workEdit->text().trimmed(), recordError)) {
            m_feedback->setText(m_feedback->text() + QStringLiteral(" Историю попытки сохранить не удалось: %1")
                                                      .arg(recordError));
            m_feedback->setStyleSheet(QStringLiteral("color: #b00020;"));
        } else {
            if (correct) {
                m_currentTask->solved = true;
            }
            if (m_dataChanged) m_dataChanged();
        }
    }
}
