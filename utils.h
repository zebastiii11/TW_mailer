#ifndef UTILS_H
#define UTILS_H

#include <string>

bool parseNumber(const std::string &text, int minimum, int maximum, int &number);
bool isValidUsername(const std::string &username);

#endif 