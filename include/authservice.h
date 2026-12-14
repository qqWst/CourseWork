#pragma once

#include "task.h"

#include <QString>
#include <optional>

class AuthService final {
public:
    bool hasAccounts(bool &hasAccounts, QString &error) const;
    bool registerAccount(const QString &username, const QString &password,
                         User &createdUser, QString &error) const;
    std::optional<User> authenticate(const QString &username, const QString &password,
                                     QString &error) const;
};
