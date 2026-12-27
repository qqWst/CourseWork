#include "pages/practicepage.h"

#include "exercise.h"
#include "exercisesupport.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QFont>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayoutItem>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSignalBlocker>
#include <QStringList>
#include <QStyle>
#include <QTextBrowser>
#include <QVBoxLayout>

#include <algorithm>
#include <cstddef>

using namespace std;

namespace {

void setFeedbackStyle(QLabel *label, const QString &objectName) {
    label->setObjectName(objectName);
    label->style()->unpolish(label);
    label->style()->polish(label);
}

void clearFeedback(QLabel *label) {
    setFeedbackStyle(label, QString("hint"));
    label->clear();
}

constexpr int maximumLevel = 5;

}  // namespace

PracticePage::PracticePage(QWidget *parent)
    : QWidget(parent) {
    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    mTypes = new QListWidget(this);
    mTypes->setObjectName(QString("navigation"));
    mTypes->setMinimumWidth(230);
    const vector<const ExerciseStrategy *> strategies = ExerciseRegistry::instance().strategies();
    for (const ExerciseStrategy *strategy : strategies) {
        mTypes->addItem(QString::fromUtf8(strategy->label().c_str()));
    }
    root->addWidget(mTypes);

    auto *content = new QVBoxLayout;
    content->setSpacing(12);

    // Название алгоритма
    mTitle = new QLabel(this);
    mTitle->setObjectName(QString("title"));
    content->addWidget(mTitle);

    // Выбор сложности — сразу под названием алгоритма, без подписи справа
    auto *difficultyRow = new QHBoxLayout;
    difficultyRow->setSpacing(10);
    auto *difficultyLabel = new QLabel(QString("Сложность:"), this);
    QFont difficultyFont = difficultyLabel->font();
    difficultyFont.setBold(true);
    difficultyLabel->setFont(difficultyFont);

    mDifficulty = new QComboBox(this);
    mDifficulty->setMinimumWidth(380);
    mDifficulty->setMinimumContentsLength(24);
    mDifficulty->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    mDifficulty->view()->setMinimumWidth(440);
    mDifficulty->setToolTip(QString(
        "Уровень 1 — самые простые числа, уровень 5 — самые большие.\n"
        "Диапазоны чисел указаны рядом с названием уровня.\n"
        "При ручном вводе чисел уровень подставляется автоматически."));

    difficultyRow->addWidget(difficultyLabel);
    difficultyRow->addWidget(mDifficulty);
    difficultyRow->addStretch();
    content->addLayout(difficultyRow);

    mStatement = new QLabel(this);
    mStatement->setWordWrap(true);
    mStatement->setObjectName(QString("hint"));
    content->addWidget(mStatement);

    mFormHost = new QWidget(this);
    mFormLayout = new QFormLayout(mFormHost);
    mFormLayout->setContentsMargins(0, 0, 0, 0);
    mFormLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    content->addWidget(mFormHost);

    auto *answerRow = new QHBoxLayout;
    mAnswer = new QLineEdit(this);
    mAnswer->setPlaceholderText(QString("Ваш ответ; для дроби — p/q"));
    mAnswer->setMaxLength(100);
    mRandomButton = new QPushButton(QString("Случайное условие"), this);
    mRandomButton->setObjectName(QString("secondaryButton"));
    mCheckButton = new QPushButton(QString("Проверить"), this);
    mCheckButton->setObjectName(QString("primaryButton"));
    answerRow->addWidget(mAnswer, 1);
    answerRow->addWidget(mRandomButton);
    answerRow->addWidget(mCheckButton);
    content->addLayout(answerRow);

    mFeedback = new QLabel(this);
    clearFeedback(mFeedback);
    mFeedback->setWordWrap(true);
    content->addWidget(mFeedback);

    mSolutionButton = new QPushButton(QString("Показать ход решения"), this);
    mSolutionButton->setObjectName(QString("secondaryButton"));
    mSolutionButton->setCheckable(true);
    auto *solutionRow = new QHBoxLayout;
    solutionRow->addWidget(mSolutionButton);
    solutionRow->addStretch();
    content->addLayout(solutionRow);

    mSolutionBox = new QGroupBox(QString("Ход решения"), this);
    auto *solutionLayout = new QVBoxLayout(mSolutionBox);
    solutionLayout->setContentsMargins(10, 8, 10, 8);
    mSolutionView = new QTextBrowser(mSolutionBox);
    mSolutionView->setOpenExternalLinks(false);
    mSolutionView->setMinimumHeight(150);
    mSolutionView->setMaximumHeight(240);
    solutionLayout->addWidget(mSolutionView);
    content->addWidget(mSolutionBox);

    content->addStretch();
    root->addLayout(content, 1);

    setSolutionVisible(false);

    connect(mTypes, &QListWidget::currentRowChanged,
            this, [this](int row) { selectStrategy(row); });
    connect(mRandomButton, &QPushButton::clicked, this,
            [this] { generateRandomProblem(); });
    connect(mCheckButton, &QPushButton::clicked, this,
            [this] { checkAnswer(); });
    connect(mAnswer, &QLineEdit::returnPressed, this,
            [this] { checkAnswer(); });
    connect(mDifficulty, &QComboBox::currentIndexChanged, this,
            [this](int index) {
                const int level = mDifficulty->itemData(index).toInt();
                if (level > 0) {
                    mLevel = level;
                }
                mLevelDetected = false;
                generateRandomProblem();
            });
    connect(mSolutionButton, &QPushButton::toggled, this,
            [this](bool checked) { setSolutionVisible(checked); });

    if (!strategies.empty()) {
        mTypes->setCurrentRow(0);
        generateRandomProblem();
    }
}

void PracticePage::populateDifficultyLevels() {
    QSignalBlocker blocker(mDifficulty);
    mDifficulty->clear();

    if (!mStrategy) {
        mDifficulty->setEnabled(false);
        return;
    }

    const vector<ExerciseLevel> levels = ExerciseSupport::levels(mKind);
    if (levels.empty()) {
        for (int level = 1; level <= maximumLevel; ++level) {
            mDifficulty->addItem(QString("Уровень %1").arg(level), level);
        }
    } else {
        for (size_t index = 0; index < levels.size(); ++index) {
            const int level = static_cast<int>(index) + 1;
            const QString title = QString::fromUtf8(levels[index].title.c_str());
            const QString hint = QString::fromUtf8(levels[index].hint.c_str());
            mDifficulty->addItem(QString("%1 · %2 — %3").arg(level).arg(title, hint), level);
        }
    }

    mDifficulty->setEnabled(true);
    const int level = clamp(mLevel, 1, mDifficulty->count());
    mDifficulty->setCurrentIndex(level - 1);
}

void PracticePage::setSolutionVisible(bool visible) {
    if (mSolutionBox) {
        mSolutionBox->setVisible(visible);
    }
    if (mSolutionButton) {
        mSolutionButton->setChecked(visible);
        mSolutionButton->setText(visible ? QString("Скрыть ход решения")
                                         : QString("Показать ход решения"));
    }
}

// Уровень пересчитывается по введённым вручную числам и выставляется в том же списке.
void PracticePage::syncDifficultyWithInput() {
    if (!mStrategy || !mDifficulty->isEnabled()) {
        return;
    }
    map<string, string> values;
    ExerciseData data;
    QString error;
    if (!readProblem(values, data, error)) {
        mLevelDetected = false;
        return;
    }
    const int detected = ExerciseSupport::levelFor(mKind, data);
    if (detected <= 0) {
        mLevelDetected = false;
        return;
    }

    mLevelDetected = true;
    mLevel = detected;
    const int index = mDifficulty->findData(detected);
    if (index >= 0 && index != mDifficulty->currentIndex()) {
        QSignalBlocker blocker(mDifficulty);
        mDifficulty->setCurrentIndex(index);
    }
}

void PracticePage::selectStrategy(int row) {
    const vector<const ExerciseStrategy *> strategies = ExerciseRegistry::instance().strategies();
    if (row < 0 || row >= static_cast<int>(strategies.size())) {
        mStrategy = nullptr;
        populateDifficultyLevels();
        return;
    }
    mStrategy = strategies.at(static_cast<size_t>(row));
    mKind = mStrategy->kind();
    mTitle->setText(QString::fromUtf8(mStrategy->label().c_str()));
    clearFeedback(mFeedback);
    mAnswer->clear();
    mLevelDetected = false;
    setSolutionVisible(false);
    while (QLayoutItem *item = mFormLayout->takeAt(0)) {
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }
    mFields.clear();
    for (const ExerciseField &field : mStrategy->fields()) {
        auto *edit = new QLineEdit(QString::fromUtf8(field.defaultValue.c_str()), mFormHost);
        edit->setPlaceholderText(QString::fromUtf8(field.placeholder.c_str()));
        edit->setMaxLength(200);
        mFields.emplace(field.key, edit);
        mFormLayout->addRow(QString::fromUtf8(field.label.c_str()), edit);
        connect(edit, &QLineEdit::textChanged, this, [this] {
            clearFeedback(mFeedback);
            updateStatement();
        });
        // textEdited срабатывает только при вводе пользователем, но не при setText()
        connect(edit, &QLineEdit::textEdited, this,
                [this] { syncDifficultyWithInput(); });
    }
    populateDifficultyLevels();
    updateStatement();
}

void PracticePage::generateRandomProblem() {
    if (!mStrategy) {
        return;
    }
    const quint32 seed = QRandomGenerator::global()->generate();
    const ExerciseData data = mStrategy->generate(mLevel, seed);
    for (const auto &entry : mFields) {
        const auto value = data.find(entry.first);
        if (value != data.end()) {
            entry.second->setText(QString::fromUtf8(value->second.c_str()));
        }
    }
    mAnswer->clear();
    clearFeedback(mFeedback);
    mLevelDetected = false;
    setSolutionVisible(false);
    updateStatement();
}

bool PracticePage::readProblem(map<string, string> &values, ExerciseData &data,
                               QString &error) const {
    values.clear();
    if (!mStrategy) {
        error = QString("Сначала выберите тип задания.");
        return false;
    }
    for (const auto &entry : mFields) {
        values[entry.first] = entry.second->text().trimmed().toStdString();
    }
    string validationError;
    if (!mStrategy->buildData(values, data, validationError)) {
        error = QString::fromUtf8(validationError.c_str());
        return false;
    }
    error.clear();
    return true;
}

void PracticePage::updateStatement() {
    if (!mStrategy) {
        mStatement->clear();
        updateSolution();
        return;
    }
    map<string, string> values;
    ExerciseData data;
    QString error;
    if (!readProblem(values, data, error)) {
        mStatement->setText(error);
        updateSolution();
        return;
    }
    mStatement->setText(QString::fromUtf8(mStrategy->statement(data).c_str()));
    updateSolution();
}

void PracticePage::updateSolution() {
    if (!mSolutionView) {
        return;
    }
    map<string, string> values;
    ExerciseData data;
    QString error;
    QStringList lines;

    if (mStrategy && readProblem(values, data, error)) {
        for (const string &step : mStrategy->solutionSteps(data)) {
            lines << QString::fromUtf8(step.c_str());
        }
    } else if (!error.isEmpty()) {
        lines << error;
    }
    if (lines.isEmpty()) {
        lines << QString("Для текущего условия ход решения недоступен.");
    }
    mSolutionView->setPlainText(lines.join(QLatin1Char('\n')));
}

void PracticePage::checkAnswer() {
    map<string, string> values;
    ExerciseData data;
    QString error;
    if (!readProblem(values, data, error)) {
        setFeedbackStyle(mFeedback, QString("warningLabel"));
        mFeedback->setText(error);
        return;
    }
    const ExerciseCheck result = mStrategy->check(data, mAnswer->text().trimmed().toStdString());
    setFeedbackStyle(mFeedback, result.valid && result.correct
                                  ? QString("successLabel")
                                  : QString("warningLabel"));
    mFeedback->setText(QString::fromUtf8(result.message.c_str()));
    if (result.valid && result.correct) {
        setSolutionVisible(true);
    }
}