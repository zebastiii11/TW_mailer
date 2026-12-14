#ifndef CLIENT_INPUT_H
#define CLIENT_INPUT_H

#include <string>

bool readInput(const std::string &prompt, std::string &text);
bool readUsername(const std::string &prompt, std::string &username);

#endif