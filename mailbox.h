#ifndef MAILBOX_H
#define MAILBOX_H

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

bool initMailbox(const std::string &directory);

std::vector<std::string> listSubjects(const std::string &user);
bool openMessage(const std::string &user, int number, std::ifstream &file);
bool deleteMessage(const std::string &user, int number);

bool startMessage(const std::string &receiver, std::ofstream &file, std::filesystem::path &tempPath);
bool finishMessage(const std::string &receiver, const std::filesystem::path &tempPath);
void discardMessage(const std::filesystem::path &tempPath);

#endif