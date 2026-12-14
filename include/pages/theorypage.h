#pragma once

#include <QWidget>

class QListWidget;
class QTextBrowser;

class TheoryPage final : public QWidget {
public:
    explicit TheoryPage(QWidget *parent = nullptr);

private:
    void loadTopic(int row);

    QListWidget *m_topics = nullptr;
    QTextBrowser *m_browser = nullptr;
};
