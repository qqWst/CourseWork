#pragma once

#include "authservice.h"

#include <QDialog>

class QLabel;
class QLineEdit;
class QPushButton;

class AuthDialog final : public QDialog {
public:
    explicit AuthDialog(QWidget *parent = nullptr);

    User authenticatedUser() const;

private:
    void submit();
    void toggleRegistration();
    void updateMode();
    void showError(const QString &text);

    AuthService m_authService;
    User m_user;
    bool m_firstRun = false;
    bool m_registrationMode = false;
    QString m_setupError;

    QLabel *m_hint = nullptr;
    QLabel *m_errorLabel = nullptr;
    QLineEdit *m_usernameEdit = nullptr;
    QLineEdit *m_passwordEdit = nullptr;
    QLineEdit *m_confirmationEdit = nullptr;
    QPushButton *m_submitButton = nullptr;
    QPushButton *m_registerButton = nullptr;
};
