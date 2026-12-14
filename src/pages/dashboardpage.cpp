#include "pages/dashboardpage.h"

#include "pages/pageids.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

using namespace std;

DashboardPage::DashboardPage(NavigateCallback navigate, QWidget *parent)
    : QWidget(parent), m_navigate(::move(navigate))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(32, 28, 32, 28);
    layout->setSpacing(16);

    auto *title = new QLabel(QStringLiteral("CryptoMath Educator"), this);
    title->setObjectName(QStringLiteral("title"));

    auto *lead = new QLabel(
        QStringLiteral("Учебная программа по математическим основам криптографии.\n\n"
                       "В разделе «Теория» разобраны пять тем: алгебраические структуры, "
                       "сравнения по модулю, простые числа и функция Эйлера, алгоритм "
                       "Евклида и реализация на C++. В разделе «Практика» можно решать "
                       "задания по шагам и сразу видеть, где допущена ошибка."), this);
    lead->setWordWrap(true);

    auto *buttons = new QHBoxLayout;
    auto *practice = new QPushButton(QStringLiteral("Начать практику"), this);
    auto *theory = new QPushButton(QStringLiteral("Открыть теорию"), this);
    auto *tasks = new QPushButton(QStringLiteral("База заданий"), this);
    buttons->addWidget(practice);
    buttons->addWidget(theory);
    buttons->addWidget(tasks);
    buttons->addStretch();

    auto *note = new QLabel(
        QStringLiteral("Карточки и история практики сохраняются в PostgreSQL для текущего профиля."),
        this);
    note->setWordWrap(true);
    note->setObjectName(QStringLiteral("hint"));

    layout->addWidget(title);
    layout->addWidget(lead);
    layout->addLayout(buttons);
    layout->addWidget(note);
    layout->addStretch();

    connect(practice, &QPushButton::clicked, this, [this] {
        if (m_navigate) m_navigate(PracticePageIndex);
    });
    connect(theory, &QPushButton::clicked, this, [this] {
        if (m_navigate) m_navigate(TheoryPageIndex);
    });
    connect(tasks, &QPushButton::clicked, this, [this] {
        if (m_navigate) m_navigate(TasksPageIndex);
    });
}
