
#include "UserConfig.h"

UserConfig::UserConfig()
    : userName(""), userEmail("") {
}

void UserConfig::setUserName(const std::string& name) {
    userName = name;
}

void UserConfig::setUserEmail(const std::string& email) {
    userEmail = email;
}

const std::string& UserConfig::getUserName() const {
    return userName;
}

const std::string& UserConfig::getUserEmail() const {
    return userEmail;
}

bool UserConfig::isConfigured() const {
    return !userName.empty() && !userEmail.empty();
}
