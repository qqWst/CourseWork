#include "database.h"

#include <QCoreApplication>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

using namespace std;

Database &Database::instance()
{
    static Database database;
    return database;
}

Database::~Database()
{
    close();
}

bool Database::open(QString &error)
{
    error.clear();
    if (m_connection.isOpen()) {
        return true;
    }

    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QPSQL"))) {
        error = QStringLiteral(
            "Не найден драйвер Qt QPSQL. Установите компонент Qt SQL PostgreSQL "
            "и проверьте наличие плагина sqldrivers.");
        return false;
    }

    m_connectionName = QStringLiteral("CryptoMathEducator-%1")
                          .arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
    m_connection = QSqlDatabase::addDatabase(QStringLiteral("QPSQL"), m_connectionName);
    if (!m_connection.isValid()) {
        error = QStringLiteral(
            "Qt обнаружил имя драйвера QPSQL, но не смог загрузить сам драйвер. "
            "Это ошибка Qt SQL-плагина, а не соединения с сервером PostgreSQL.\n\n"
            "Проверьте qsqlpsql.dll для активного Qt Kit и доступность совместимого "
            "libpq.dll (вместе с его зависимостями) в PATH. Qt, плагин и PostgreSQL "
            "клиентская библиотека должны совпадать по разрядности; плагин должен "
            "соответствовать версии Qt и MinGW/MSVC. Для подробностей временно задайте "
            "QT_DEBUG_PLUGINS=1 в окружении запуска.");
        close();
        return false;
    }
    m_connection.setHostName(qEnvironmentVariable("PGHOST", "localhost"));
    m_connection.setDatabaseName(qEnvironmentVariable("PGDATABASE", "cryptomath_educator"));
    m_connection.setUserName(qEnvironmentVariable("PGUSER", "cryptomath_app"));

    bool portOk = false;
    const int port = qEnvironmentVariable("PGPORT", "5432").toInt(&portOk);
    if (!portOk || port < 1 || port > 65535) {
        error = QStringLiteral("Параметр PGPORT должен быть числом от 1 до 65535.");
        close();
        return false;
    }
    m_connection.setPort(port);

    const QString password = qEnvironmentVariable("PGPASSWORD");
    if (!password.isEmpty()) {
        m_connection.setPassword(password);
    }
    m_connection.setConnectOptions(
        QStringLiteral("connect_timeout=5;application_name=CryptoMathEducator"));

    if (!m_connection.open()) {
        const QSqlError cause = m_connection.lastError();
        const QString reason = userMessage(cause);
        close();
        error = QStringLiteral("Не удалось подключиться к PostgreSQL. %1\n\n"
                               "Проверьте PGHOST, PGPORT, PGDATABASE, PGUSER, пароль роли "
                               "и наличие сервера.")
                    .arg(reason);
        return false;
    }
    return true;
}

bool Database::checkSchema(QString &error) const
{
    error.clear();
    if (!m_connection.isOpen()) {
        error = QStringLiteral("Соединение с PostgreSQL не открыто.");
        return false;
    }

    QSqlQuery query(m_connection);
    if (!query.exec(QStringLiteral(
            "SELECT to_regclass('public.app_user') IS NOT NULL "
            "AND to_regclass('public.practice_task') IS NOT NULL "
            "AND to_regclass('public.task_attempt') IS NOT NULL"))) {
        error = userMessage(query.lastError());
        return false;
    }
    if (!query.next() || !query.value(0).toBool()) {
        error = QStringLiteral(
            "Схема базы данных не установлена. Выполните database/schema.sql "
            "в базе cryptomath_educator (см. README.md). Исходные данные не изменены.");
        return false;
    }
    return true;
}

void Database::close()
{
    if (m_connectionName.isEmpty()) {
        return;
    }
    m_connection.close();
    m_connection = QSqlDatabase();
    QSqlDatabase::removeDatabase(m_connectionName);
    m_connectionName.clear();
}

bool Database::isOpen() const
{
    return m_connection.isOpen();
}

QSqlDatabase Database::connection() const
{
    return m_connection;
}

QString Database::userMessage(const QSqlError &error)
{
    const QString code = error.nativeErrorCode();
    if (code == QStringLiteral("28P01") || code == QStringLiteral("28000")) {
        return QStringLiteral("Не удалось проверить учётные данные PostgreSQL.");
    }
    if (code == QStringLiteral("3D000")) {
        return QStringLiteral("База данных не найдена. Проверьте PGDATABASE.");
    }
    if (code == QStringLiteral("42P01") || code == QStringLiteral("3F000")) {
        return QStringLiteral("Не найдена таблица или схема приложения. Выполните database/schema.sql.");
    }
    if (code == QStringLiteral("42501")) {
        return QStringLiteral("Недостаточно прав PostgreSQL для этой операции.");
    }
    if (code == QStringLiteral("23505")) {
        return QStringLiteral("Запись с таким уникальным значением уже существует.");
    }
    if (code == QStringLiteral("23503")) {
        return QStringLiteral("Связанная запись уже удалена или недоступна.");
    }
    if (code.startsWith(QStringLiteral("08"))) {
        return QStringLiteral("Соединение с сервером базы данных потеряно.");
    }
    return QStringLiteral("Операция с PostgreSQL не выполнена. Проверьте подключение и права доступа.");
}
