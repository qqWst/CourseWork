#pragma once

#include "task.h"

#include <QMainWindow>

class DashboardPage;
class QListWidget;
class PracticePage;
class QStackedWidget;
class TasksPage;

class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(User user, QWidget *parent = nullptr);

signals:
    void logoutRequested();

private:
    void buildInterface();
    void navigateTo(int pageIndex);
    void refreshDependentPages();

    User m_user;
    QListWidget *m_navigation = nullptr;
    QStackedWidget *m_pages = nullptr;
    DashboardPage *m_dashboardPage = nullptr;
    TasksPage *m_tasksPage = nullptr;
    PracticePage *m_practicePage = nullptr;
};
