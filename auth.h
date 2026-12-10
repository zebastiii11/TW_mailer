#ifndef AUTH_H
#define AUTH_H

#include <string>

void initBlacklist(const std::string &path);
bool tryLogin(const std::string &ip, const std::string &username, const std::string &password);

#endif