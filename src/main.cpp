#include "authdialog.h"
#include "database.h"
#include "mainwindow.h"
#include "theme.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDialog>
#include <QMessageBox>

using namespace std;

namespace {
constexpr int kLogoutRequestedExitCode = 74;
}

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("CryptoMathEducator"));
    QCoreApplication::setOrganizationName(QStringLiteral("CryptoMath"));
    QApplication::setApplicationDisplayName(QStringLiteral("CryptoMath Educator"));
    Theme::apply(application);

    QString error;
    Database &database = Database::instance();
    if (!database.open(error)) {
        QMessageBox::critical(nullptr, QStringLiteral("Подключение к PostgreSQL"), error);
        return 1;
    }
    if (!database.checkSchema(error)) {
        QMessageBox::critical(nullptr, QStringLiteral("Настройка базы данных"), error);
        return 1;
    }

    while (true) {
        AuthDialog login;
        if (login.exec() != QDialog::Accepted) {
            return 0;
        }

        MainWindow window(login.authenticatedUser());
        QObject::connect(&window, &MainWindow::logoutRequested, &application, [&application] {
            application.exit(kLogoutRequestedExitCode);
        });
        window.show();

        const int result = application.exec();
        if (result != kLogoutRequestedExitCode) {
            return result;
        }
    }
}
