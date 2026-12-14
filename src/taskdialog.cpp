#include "taskdialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

#include <string>

using namespace std;

namespace {
QLineEdit *makeNumberEdit(QWidget *parent)
{
    auto *edit = new QLineEdit(parent);
    edit->setMaxLength(10);
    edit->setPlaceholderText(QStringLiteral("0–1 000 000 000"));
    edit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("[0-9]{0,10}")), edit));
    return edit;
}
}

TaskDialog::TaskDialog(const TaskRecord *existingTask, QWidget *parent)
    : QDialog(parent), m_editing(existingTask != nullptr)
{
    if (existingTask) {
        m_task = *existingTask;
    }
    setWindowTitle(m_editing ? QStringLiteral("Изменить задание")
                             : QStringLiteral("Новое практическое задание"));
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    setMinimumWidth(560);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(20, 20, 20, 20);
    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("dialogCard"));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(24, 22, 24, 22);
    layout->setSpacing(14);

    auto *heading = new QLabel(m_editing ? QStringLiteral("Параметры задания")
                                         : QStringLiteral("Создайте математическую задачу"), card);
    heading->setObjectName(QStringLiteral("sectionTitle"));
    layout->addWidget(heading);
    auto *description = new QLabel(
        QStringLiteral("Эталонный ответ вычисляется автоматически и сохраняется в PostgreSQL."), card);
    description->setObjectName(QStringLiteral("mutedLabel"));
    description->setWordWrap(true);
    layout->addWidget(description);

    auto *form = new QFormLayout;
    form->setVerticalSpacing(12);
    form->setLabelAlignment(Qt::AlignLeft);

    m_titleEdit = new QLineEdit(card);
    m_titleEdit->setMaxLength(120);
    m_titleEdit->setPlaceholderText(QStringLiteral("Например, НОД для контрольного примера"));
    form->addRow(QStringLiteral("Название"), m_titleEdit);

    m_algorithmCombo = new QComboBox(card);
    for (const auto &entry : CryptoMath::algorithmCatalog()) {
        m_algorithmCombo->addItem(QString::fromUtf8(entry.second.label.c_str()),
                                  QString::fromStdString(entry.second.key));
    }
    form->addRow(QStringLiteral("Алгоритм"), m_algorithmCombo);

    m_aLabel = new QLabel(QStringLiteral("Операнд A"), card);
    m_aEdit = makeNumberEdit(card);
    form->addRow(m_aLabel, m_aEdit);

    m_bLabel = new QLabel(QStringLiteral("Операнд B"), card);
    m_bEdit = makeNumberEdit(card);
    form->addRow(m_bLabel, m_bEdit);

    m_nLabel = new QLabel(QStringLiteral("Модуль N"), card);
    m_nEdit = makeNumberEdit(card);
    form->addRow(m_nLabel, m_nEdit);
    layout->addLayout(form);

    m_hintLabel = new QLabel(card);
    m_hintLabel->setObjectName(QStringLiteral("hint"));
    m_hintLabel->setWordWrap(true);
    layout->addWidget(m_hintLabel);

    auto *buttons = new QDialogButtonBox(card);
    QPushButton *saveButton = buttons->addButton(
        m_editing ? QStringLiteral("Сохранить изменения") : QStringLiteral("Создать задание"),
        QDialogButtonBox::AcceptRole);
    saveButton->setObjectName(QStringLiteral("primaryButton"));
    QPushButton *cancelButton = buttons->addButton(QStringLiteral("Отмена"), QDialogButtonBox::RejectRole);
    cancelButton->setObjectName(QStringLiteral("secondaryButton"));
    layout->addSpacing(4);
    layout->addWidget(buttons);
    root->addWidget(card);

    if (existingTask) {
        m_titleEdit->setText(existingTask->title);
        const QString key = QString::fromStdString(CryptoMath::algorithmKey(existingTask->algorithm));
        const int index = m_algorithmCombo->findData(key);
        if (index >= 0) {
            m_algorithmCombo->setCurrentIndex(index);
        }
        m_aEdit->setText(QString::number(existingTask->a));
        m_bEdit->setText(QString::number(existingTask->b));
        m_nEdit->setText(QString::number(existingTask->n));
    }

    connect(m_algorithmCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { updateAlgorithmFields(); });
    connect(saveButton, &QPushButton::clicked, this, [this] { saveInput(); });
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    updateAlgorithmFields();
}

TaskRecord TaskDialog::task() const
{
    return m_task;
}

void TaskDialog::updateAlgorithmFields()
{
    CryptoMath::Algorithm algorithm = CryptoMath::Algorithm::Euclid;
    CryptoMath::algorithmFromKey(m_algorithmCombo->currentData().toString().toStdString(), algorithm);

    bool showA = false;
    bool showB = false;
    bool showN = false;
    QString hint;
    switch (algorithm) {
    case CryptoMath::Algorithm::Euclid:
        showA = true;
        showB = true;
        hint = QStringLiteral("Укажите A и B. Программа найдёт НОД(A, B); одновременно нулевые значения запрещены.");
        break;
    case CryptoMath::Algorithm::ModularInverse:
        showA = true;
        showN = true;
        hint = QStringLiteral("Найдём A⁻¹ mod N. Обратный элемент существует, если НОД(A, N) = 1.");
        break;
    case CryptoMath::Algorithm::ModularPower:
        showA = true;
        showB = true;
        showN = true;
        hint = QStringLiteral("Вычислим Aᴮ mod N быстрым возведением в степень. B — неотрицательный показатель.");
        break;
    case CryptoMath::Algorithm::EulerTotient:
        showN = true;
        hint = QStringLiteral("Для заданного N вычислим φ(N) — количество чисел от 1 до N, взаимно простых с N.");
        break;
    }

    m_aLabel->setVisible(showA);
    m_aEdit->setVisible(showA);
    m_bLabel->setVisible(showB);
    m_bEdit->setVisible(showB);
    m_nLabel->setVisible(showN);
    m_nEdit->setVisible(showN);
    m_hintLabel->setText(hint);
}

void TaskDialog::saveInput()
{
    const QString title = m_titleEdit->text().trimmed();
    if (title.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Проверьте данные"),
                             QStringLiteral("Введите название задания."));
        m_titleEdit->setFocus();
        return;
    }

    CryptoMath::Algorithm algorithm = CryptoMath::Algorithm::Euclid;
    if (!CryptoMath::algorithmFromKey(m_algorithmCombo->currentData().toString().toStdString(), algorithm)) {
        QMessageBox::warning(this, QStringLiteral("Проверьте данные"),
                             QStringLiteral("Выберите алгоритм из списка."));
        return;
    }

    const auto parse = [](QLineEdit *edit, bool required, qint64 &value,
                          const QString &fieldName, QString &message) {
        const QString text = edit->text().trimmed();
        if (!required && text.isEmpty()) {
            value = 0;
            return true;
        }
        bool ok = false;
        value = text.toLongLong(&ok);
        if (!ok || value < 0 || value > CryptoMath::kMaximumOperand) {
            message = QStringLiteral("Поле «%1» должно содержать целое число от 0 до 1 000 000 000.")
                          .arg(fieldName);
            return false;
        }
        return true;
    };

    bool needsA = false;
    bool needsB = false;
    bool needsN = false;
    switch (algorithm) {
    case CryptoMath::Algorithm::Euclid: needsA = true; needsB = true; break;
    case CryptoMath::Algorithm::ModularInverse: needsA = true; needsN = true; break;
    case CryptoMath::Algorithm::ModularPower: needsA = true; needsB = true; needsN = true; break;
    case CryptoMath::Algorithm::EulerTotient: needsN = true; break;
    }

    qint64 a = 0;
    qint64 b = 0;
    qint64 n = 0;
    QString error;
    if (!parse(m_aEdit, needsA, a, QStringLiteral("A"), error) ||
        !parse(m_bEdit, needsB, b, QStringLiteral("B"), error) ||
        !parse(m_nEdit, needsN, n, QStringLiteral("N"), error)) {
        QMessageBox::warning(this, QStringLiteral("Проверьте данные"), error);
        return;
    }

    CryptoMath::Input input{algorithm, a, b, n};
    CryptoMath::Solution solution;
    string mathError;
    if (!CryptoMath::solve(input, solution, mathError)) {
        QMessageBox::warning(this, QStringLiteral("Проверьте данные"),
                             QString::fromUtf8(mathError.c_str()));
        return;
    }

    m_task.title = title;
    m_task.algorithm = algorithm;
    m_task.a = a;
    m_task.b = b;
    m_task.n = n;
    m_task.expectedResult = static_cast<qint64>(solution.answer);
    if (!m_editing) {
        m_task.id = 0;
        m_task.solved = false;
    }
    accept();
}
