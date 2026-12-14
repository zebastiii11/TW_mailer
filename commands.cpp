#include "commands.h"
#include "auth.h"
#include "mailbox.h"
#include "socket_utils.h"
#include "utils.h"

#include <climits>
#include <iostream>

// Daten einer Verbindung, user ist leer solange niemand angemeldet ist
struct Session
{
    int fd;
    std::string ip;
    std::string user;
};

static bool handleLogin(Session &session)
{
    std::string username;
    std::string password;

    if (!receiveLine(session.fd, username) || !receiveLine(session.fd, password))
    {
        return false;
    }

    if (!session.user.empty() || !isValidUsername(username) || !tryLogin(session.ip, username, password))
    {
        return sendAll(session.fd, "ERR\n");
    }

    session.user = username;
    std::cout << "LOGIN: " << username << " (" << session.ip << ")" << std::endl;
    return sendAll(session.fd, "OK\n");
}

static bool handleSend(Session &session)
{
    std::string receiver;
    std::string subject;
    std::string line;

    if (!receiveLine(session.fd, receiver) || !receiveLine(session.fd, subject))
    {
        return false;
    }

    std::ofstream file;
    std::filesystem::path tempPath;

    bool valid = !session.user.empty() && isValidUsername(receiver) && subject.size() <= 80 && startMessage(receiver, file, tempPath);

    if (valid)
    {
        file << session.user << '\n' << receiver << '\n' << subject << '\n';
    }

    // Text immer bis zum Punkt lesen, auch bei ERR
    bool connected = true;

    while (true)
    {
        if (!receiveLine(session.fd, line))
        {
            connected = false;
            break;
        }

        if (line == ".")
        {
            break;
        }

        if (valid)
        {
            file << line << '\n';
        }
    }

    if (valid)
    {
        file.close();
        valid = connected && !file.fail() && finishMessage(receiver, tempPath);

        if (!valid)
        {
            discardMessage(tempPath);
        }
    }

    if (!connected)
    {
        return false;
    }

    if (valid)
    {
        std::cout << "SEND: " << session.user << " -> " << receiver << std::endl;
    }

    if(valid){
            return sendAll(session.fd, "OK\n");

    } else{
            return sendAll(session.fd, "ERR\n");

    }
}

static bool handleList(Session &session)
{
    if (session.user.empty())
    {
        return sendAll(session.fd, "ERR\n");
    }

    std::vector<std::string> subjects = listSubjects(session.user);
    std::string response = std::to_string(subjects.size()) + "\n";

    for (const std::string &subject : subjects)
    {
        response += subject + "\n";
    }

    return sendAll(session.fd, response);
}

static bool handleRead(Session &session)
{
    std::string numberText;

    if (!receiveLine(session.fd, numberText))
    {
        return false;
    }

    int number;
    std::ifstream file;

    if (session.user.empty() || !parseNumber(numberText, 1, INT_MAX, number) || !openMessage(session.user, number, file))
    {
        return sendAll(session.fd, "ERR\n");
    }

    if (!sendAll(session.fd, "OK\n"))
    {
        return false;
    }

    // Zeilenweise senden, damit grosse Nachrichten nicht ganz im Speicher liegen
    std::string line;

    while (std::getline(file, line))
    {
        if (!sendAll(session.fd, line + "\n"))
        {
            return false;
        }
    }

    return sendAll(session.fd, ".\n");
}

static bool handleDel(Session &session)
{
    std::string numberText;

    if (!receiveLine(session.fd, numberText))
    {
        return false;
    }

    int number;

    if (session.user.empty() || !parseNumber(numberText, 1, INT_MAX, number) || !deleteMessage(session.user, number))
    {
        return sendAll(session.fd, "ERR\n");
    }

    std::cout << "DEL: " << session.user << " Nachricht " << number << std::endl;
    return sendAll(session.fd, "OK\n");
}

// Liest Befehle bis QUIT oder bis die Verbindung abbricht
void handleClient(int clientFd, const std::string &clientIp)
{
    Session session;
    session.fd = clientFd;
    session.ip = clientIp;

    std::string command;
    bool ok = true;

    while (ok && receiveLine(clientFd, command))
    {
        if (command == "QUIT")
        {
            break;
        }
        else if (command == "LOGIN")
        {
            ok = handleLogin(session);
        }
        else if (command == "SEND")
        {
            ok = handleSend(session);
        }
        else if (command == "LIST")
        {
            ok = handleList(session);
        }
        else if (command == "READ")
        {
            ok = handleRead(session);
        }
        else if (command == "DEL")
        {
            ok = handleDel(session);
        }
        else
        {
            ok = sendAll(clientFd, "ERR\n");
        }
    }
}