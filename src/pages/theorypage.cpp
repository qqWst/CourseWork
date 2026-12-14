#include "pages/theorypage.h"

#include <QFile>
#include <QHBoxLayout>
#include <QListWidget>
#include <QListWidgetItem>
#include <QSplitter>
#include <QTextBrowser>
#include <QVBoxLayout>

using namespace std;

namespace {
struct TheoryTopic {
    const char *title;
    const char *resource;
};

const TheoryTopic kTopics[] = {
    {"Алгебраические структуры", ":/theory/algebra.html"},
    {"Сравнения по модулю", ":/theory/mod.html"},
    {"Простые числа и функция Эйлера", ":/theory/prime_numbers.html"},
    {"Алгоритм Евклида", ":/theory/euclid.html"},
    {"Реализация на C++", ":/theory/cpp.html"}
};
}

TheoryPage::TheoryPage(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);

    auto *splitter = new QSplitter(this);
    m_topics = new QListWidget(splitter);
    m_topics->setMaximumWidth(280);
    for (const TheoryTopic &topic : kTopics) {
        auto *item = new QListWidgetItem(QString::fromUtf8(topic.title), m_topics);
        item->setData(Qt::UserRole, QString::fromUtf8(topic.resource));
    }

    m_browser = new QTextBrowser(splitter);
    m_browser->setOpenExternalLinks(true);
    m_browser->setReadOnly(true);
    splitter->addWidget(m_topics);
    splitter->addWidget(m_browser);
    splitter->setStretchFactor(1, 1);
    layout->addWidget(splitter);

    connect(m_topics, &QListWidget::currentRowChanged, this,
            [this](int row) { loadTopic(row); });
    m_topics->setCurrentRow(0);
}

void TheoryPage::loadTopic(int row)
{
    if (row < 0 || row >= m_topics->count()) {
        return;
    }
    const QString resource = m_topics->item(row)->data(Qt::UserRole).toString();
    QFile file(resource);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_browser->setPlainText(QStringLiteral("Не удалось загрузить встроенный теоретический материал."));
        return;
    }
    m_browser->setHtml(QString::fromUtf8(file.readAll()));
}
