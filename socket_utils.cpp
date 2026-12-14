#include "socket_utils.h"

#include <cstddef>
#include <cerrno>
#include <sys/socket.h>

bool sendAll(int socketFd, const std::string &text)
{
    std::size_t totalSent = 0;

    while (totalSent < text.size())
    {
        ssize_t sent = send(socketFd, text.data() + totalSent, text.size() - totalSent, MSG_NOSIGNAL);

        if (sent == -1 && errno == EINTR)   // Signal unterbrochen
        {
            continue;   // erneut versuchen
        }

        if (sent <= 0)
        {
            return false;
        }

        totalSent += sent;
    }

    return true;
}

bool receiveLine(int socketFd, std::string &line)
{
    line.clear();
    char character;

    while (true)
    {
        ssize_t received = recv(socketFd, &character, 1, 0);

        if (received == -1 && errno == EINTR) // Signal unterbrochen
        {
            continue;
        }

        if (received <= 0)
        {
            return false;
        }

        if (character == '\n')
        {
            return true;
        }

        line += character;
    }
}