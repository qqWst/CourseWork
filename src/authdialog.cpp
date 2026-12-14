#include "authdialog.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

using namespace std;

AuthDialog::AuthDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Вход в программу CryptoMath Educator"));
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);

    bool hasAccounts = false;
    if (!m_authService.hasAccounts(hasAccounts, m_setupError)) {
        m_firstRun = false;
    } else {
        m_firstRun = !hasAccounts;
    }
    m_registrationMode = m_firstRun;

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("CryptoMath Educator"), this);
    title->setObjectName(QStringLiteral("title"));

    m_hint = new QLabel(this);
    m_hint->setWordWrap(true);
    m_hint->setObjectName(QStringLiteral("hint"));

    m_usernameEdit = new QLineEdit(this);
    m_usernameEdit->setPlaceholderText(QStringLiteral("Логин"));
    m_usernameEdit->setMinimumHeight(34);
    m_usernameEdit->setMaxLength(32);
    m_usernameEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("[A-Za-z0-9_.-]{0,32}")), m_usernameEdit));

    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setPlaceholderText(QStringLiteral("Пароль"));
    m_passwordEdit->setMinimumHeight(34);
    m_passwordEdit->setMaxLength(256);

    m_confirmationEdit = new QLineEdit(this);
    m_confirmationEdit->setEchoMode(QLineEdit::Password);
    m_confirmationEdit->setPlaceholderText(QStringLiteral("Повторите пароль"));
    m_confirmationEdit->setMinimumHeight(34);
    m_confirmationEdit->setMaxLength(256);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setWordWrap(true);
    m_errorLabel->setStyleSheet(QStringLiteral("color: #b00020;"));
    m_errorLabel->setVisible(false);

    m_submitButton = new QPushButton(this);
    m_submitButton->setDefault(true);
    m_submitButton->setMinimumHeight(36);
    m_registerButton = new QPushButton(QStringLiteral("Новый пользователь"), this);
    m_registerButton->setMinimumHeight(30);

    layout->addWidget(title);
    layout->addWidget(m_hint);
    layout->addWidget(m_usernameEdit);
    layout->addWidget(m_passwordEdit);
    layout->addWidget(m_confirmationEdit);
    layout->addWidget(m_errorLabel);
    layout->addSpacing(4);
    layout->addWidget(m_submitButton);
    layout->addWidget(m_registerButton);

    setMinimumWidth(440);

    connect(m_submitButton, &QPushButton::clicked, this, [this] { submit(); });
    connect(m_registerButton, &QPushButton::clicked, this, [this] { toggleRegistration(); });
    connect(m_usernameEdit, &QLineEdit::returnPressed, this,
            [this] { m_passwordEdit->setFocus(); });
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, [this] {
        if (m_registrationMode) {
            m_confirmationEdit->setFocus();
        } else {
            submit();
        }
    });
    connect(m_confirmationEdit, &QLineEdit::returnPressed, this, [this] { submit(); });

    updateMode();
    if (!m_setupError.isEmpty()) {
        showError(m_setupError);
        m_submitButton->setEnabled(false);
        m_registerButton->setEnabled(false);
    }
    if (m_firstRun) {
        m_usernameEdit->setFocus();
    } else {
        m_passwordEdit->setFocus();
    }
    adjustSize();
}

User AuthDialog::authenticatedUser() const
{
    return m_user;
}

void AuthDialog::toggleRegistration()
{
    if (m_firstRun) {
        return;
    }
    m_registrationMode = !m_registrationMode;
    m_errorLabel->clear();
    m_errorLabel->setVisible(false);
    updateMode();
    if (m_registrationMode) {
        m_usernameEdit->setFocus();
    }
}

void AuthDialog::updateMode()
{
    m_confirmationEdit->setVisible(m_registrationMode);
    m_submitButton->setText(m_registrationMode
        ? QStringLiteral("Зарегистрироваться")
        : QStringLiteral("Войти"));
    m_registerButton->setVisible(!m_firstRun);
    m_registerButton->setText(m_registrationMode
        ? QStringLiteral("Отмена")
        : QStringLiteral("Новый пользователь"));
    m_hint->setText(m_registrationMode
        ? QStringLiteral("Создайте учебный профиль. Логин: латинские буквы, цифры, «_», «.» и «-». "
                         "Пароль хранится в PostgreSQL только в виде защищённого хеша.")
        : QStringLiteral("Введите логин и пароль. Учётные записи и прогресс хранятся в PostgreSQL."));
}

void AuthDialog::showError(const QString &text)
{
    m_errorLabel->setText(text);
    m_errorLabel->setVisible(true);
}

void AuthDialog::submit()
{
    m_errorLabel->clear();
    m_errorLabel->setVisible(false);
    const QString username = m_usernameEdit->text().trimmed();
    const QString password = m_passwordEdit->text();

    if (m_registrationMode) {
        if (password != m_confirmationEdit->text()) {
            showError(QStringLiteral("Пароли не совпадают."));
            return;
        }
        User created;
        QString error;
        if (!m_authService.registerAccount(username, password, created, error)) {
            showError(error);
            return;
        }
        m_user = created;
    } else {
        QString error;
        const optional<User> user = m_authService.authenticate(username, password, error);
        if (!error.isEmpty()) {
            showError(error);
            return;
        }
        if (!user.has_value()) {
            showError(QStringLiteral("Неверный логин или пароль."));
            m_passwordEdit->clear();
            m_passwordEdit->setFocus();
            return;
        }
        m_user = *user;
    }

    m_passwordEdit->clear();
    m_confirmationEdit->clear();
    accept();
}
