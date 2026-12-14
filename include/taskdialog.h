#pragma once

#include "task.h"

#include <QDialog>

class QComboBox;
class QLabel;
class QLineEdit;

class TaskDialog final : public QDialog {
public:
    explicit TaskDialog(const TaskRecord *existingTask = nullptr, QWidget *parent = nullptr);

    TaskRecord task() const;

private:
    void updateAlgorithmFields();
    void saveInput();

    TaskRecord m_task;
    bool m_editing = false;

    QLineEdit *m_titleEdit = nullptr;
    QComboBox *m_algorithmCombo = nullptr;
    QLabel *m_aLabel = nullptr;
    QLabel *m_bLabel = nullptr;
    QLabel *m_nLabel = nullptr;
    QLineEdit *m_aEdit = nullptr;
    QLineEdit *m_bEdit = nullptr;
    QLineEdit *m_nEdit = nullptr;
    QLabel *m_hintLabel = nullptr;
};
