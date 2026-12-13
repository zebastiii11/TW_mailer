#ifndef CLIENT_COMMANDS_H
#define CLIENT_COMMANDS_H

#include <string>

bool login(int socketFd);
bool sendMessage(int socketFd);
bool listMessages(int socketFd);
bool readOrDeleteMessage(int socketFd, const std::string &command);

#endif