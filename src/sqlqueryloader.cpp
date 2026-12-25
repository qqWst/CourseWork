#include "sqlqueryloader.h"

#include <QFile>
#include <QHash>
#include <QDebug>

namespace SqlQueryLoader {

QString load(const QString &name)
{
    static QHash<QString, QString> cache;
    const auto it = cache.constFind(name);
    if (it != cache.constEnd()) {
        return it.value();
    }

    QFile file(QString(":/queries/%1.sql").arg(name));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Не найден файл SQL-запроса:" << name;
        return QString();
    }
    const QString sql = QString::fromUtf8(file.readAll()).trimmed();
    cache.insert(name, sql);
    return sql;
}

} // namespace SqlQueryLoader