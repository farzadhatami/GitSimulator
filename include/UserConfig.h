
#ifndef USER_CONFIG_H
#define USER_CONFIG_H

#include <string>

class UserConfig {
private:
    std::string userName;
    std::string userEmail;

public:
    UserConfig();

    void setUserName(const std::string& name);
    void setUserEmail(const std::string& email);

    const std::string& getUserName() const;
    const std::string& getUserEmail() const;

    bool isConfigured() const;
};

#endif
