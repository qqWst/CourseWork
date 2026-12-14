#pragma once

#include "taskrepository.h"

#include <QWidget>

#include <functional>
#include <optional>
#include <vector>

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QTextBrowser;

class PracticePage final : public QWidget {
public:
    using DataChangedCallback = std::function<void()>;

    PracticePage(qint64 userId, DataChangedCallback dataChanged,
                 QWidget *parent = nullptr);
    void refreshTasks();

private:
    void selectAlgorithm(int row);
    void setupInputs();
    void loadSelectedTask();
    void generateRandomTask();
    void setCurrentTask(const TaskRecord &task, bool transient);
    bool readCurrentTask(TaskRecord &task, QString &error) const;
    void checkAnswer();
    void showSolution();
    QString taskQuestion(const TaskRecord &task) const;

    qint64 m_userId = 0;
    DataChangedCallback m_dataChanged;
    TaskRepository m_repository;
    std::vector<TaskRecord> m_availableTasks;
    std::optional<TaskRecord> m_currentTask;
    bool m_transientTask = false;
    CryptoMath::Algorithm m_selectedAlgorithm = CryptoMath::Algorithm::Euclid;

    QListWidget *m_topics = nullptr;
    QLabel *m_taskTitle = nullptr;
    QLabel *m_taskQuestion = nullptr;
    QLabel *m_labelA = nullptr;
    QLabel *m_labelB = nullptr;
    QLabel *m_labelN = nullptr;
    QLabel *m_feedback = nullptr;
    QLineEdit *m_inputA = nullptr;
    QLineEdit *m_inputB = nullptr;
    QLineEdit *m_inputN = nullptr;
    QLineEdit *m_workEdit = nullptr;
    QLineEdit *m_answerEdit = nullptr;
    QPushButton *m_loadButton = nullptr;
    QPushButton *m_checkButton = nullptr;
    QTextBrowser *m_solutionView = nullptr;
};
