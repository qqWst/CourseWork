#include "mainwindow.h"

#include "pages/dashboardpage.h"
#include "pages/pageids.h"
#include "pages/practicepage.h"
#include "pages/taskspage.h"
#include "pages/theorypage.h"

#include <QAction>
#include <QHBoxLayout>
#include <QListWidget>
#include <QMessageBox>
#include <QMenu>
#include <QMenuBar>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QWidget>

#include <utility>

using namespace std;

MainWindow::MainWindow(User user, QWidget *parent)
    : QMainWindow(parent), m_user(::move(user))
{
    setWindowTitle(QStringLiteral("CryptoMath Educator — пользователь %1").arg(m_user.username));
    setMinimumSize(900, 600);
    resize(1100, 720);
    buildInterface();
    statusBar()->showMessage(
        QStringLiteral("Данные: PostgreSQL %1 · Пользователь: %2")
            .arg(qEnvironmentVariable("PGDATABASE", "cryptomath_educator"), m_user.username));
    navigateTo(OverviewPage);
}

void MainWindow::buildInterface()
{
    auto *central = new QWidget(this);
    auto *root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_navigation = new QListWidget(central);
    m_navigation->setFixedWidth(210);
    m_navigation->addItem(QStringLiteral("Начало"));
    m_navigation->addItem(QStringLiteral("Теория"));
    m_navigation->addItem(QStringLiteral("Практика"));
    m_navigation->addItem(QStringLiteral("База заданий"));
    m_navigation->setObjectName(QStringLiteral("navigation"));

    m_pages = new QStackedWidget(central);
    m_dashboardPage = new DashboardPage(
        [this](int index) { navigateTo(index); }, m_pages);
    auto *theoryPage = new TheoryPage(m_pages);
    m_practicePage = new PracticePage(m_user.id, [this] {
        refreshDependentPages();
    }, m_pages);
    m_tasksPage = new TasksPage(m_user.id, [this] {
        if (m_practicePage) m_practicePage->refreshTasks();
    }, m_pages);

    m_pages->addWidget(m_dashboardPage);
    m_pages->addWidget(theoryPage);
    m_pages->addWidget(m_practicePage);
    m_pages->addWidget(m_tasksPage);

    root->addWidget(m_navigation);
    root->addWidget(m_pages, 1);
    setCentralWidget(central);

    connect(m_navigation, &QListWidget::currentRowChanged,
            this, [this](int row) { navigateTo(row); });

    QMenu *fileMenu = menuBar()->addMenu(QStringLiteral("Файл"));
    QAction *logoutAction = fileMenu->addAction(QStringLiteral("Выйти из профиля…"));
    connect(logoutAction, &QAction::triggered, this, [this] {
        if (QMessageBox::question(this, QStringLiteral("Выход из профиля"),
                QStringLiteral("Завершить текущий сеанс? Сохранённые данные останутся в PostgreSQL."),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes) {
            emit logoutRequested();
        }
    });
    fileMenu->addSeparator();
    QAction *quitAction = fileMenu->addAction(QStringLiteral("Выход"));
    connect(quitAction, &QAction::triggered, this, &QWidget::close);

    QMenu *helpMenu = menuBar()->addMenu(QStringLiteral("Справка"));
    QAction *guideAction = helpMenu->addAction(QStringLiteral("Руководство"));
    connect(guideAction, &QAction::triggered, this, [this] {
        QMessageBox::information(this, QStringLiteral("Руководство"),
            QStringLiteral("Выберите раздел в списке слева. В разделе «Теория» "
                           "доступны пять глав; в «Практике» можно решить сохранённое "
                           "или случайное задание. Карточки управляются в разделе "
                           "«База заданий»."));
    });
    QAction *aboutAction = helpMenu->addAction(QStringLiteral("О программе"));
    connect(aboutAction, &QAction::triggered, this, [this] {
        QMessageBox::about(this, QStringLiteral("О программе CryptoMath Educator"),
            QStringLiteral("CryptoMath Educator\n"
                           "Учебная программа по математическим основам криптографии.\n\n"
                           "Теория, практика и база заданий с хранением данных в PostgreSQL."));
    });
}

void MainWindow::navigateTo(int pageIndex)
{
    if (!m_pages || !m_navigation || pageIndex < 0 || pageIndex >= m_pages->count()) {
        return;
    }
    if (m_navigation->currentRow() != pageIndex) {
        m_navigation->setCurrentRow(pageIndex);
    }
    m_pages->setCurrentIndex(pageIndex);

    switch (pageIndex) {
    case TasksPageIndex:
        m_tasksPage->refresh();
        break;
    case PracticePageIndex:
        m_practicePage->refreshTasks();
        break;
    default:
        break;
    }
}

void MainWindow::refreshDependentPages()
{
    if (m_tasksPage) m_tasksPage->refresh();
    if (m_practicePage) m_practicePage->refreshTasks();
}
