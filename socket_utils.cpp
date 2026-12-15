#include "socket_utils.h"

#include <cstddef>
#include <cerrno>
#include <sys/socket.h>

bool sendAll(int socketFd, const std::string &text) //sämtliche Bytes über Socket versenden
{
    std::size_t totalSent = 0;  // Byte Anzahl zu senden von text

    while (totalSent < text.size()) // solange Bytes fehlen, weiter senden
    {
        ssize_t sent = send(socketFd, text.data() + totalSent, text.size() - totalSent, MSG_NOSIGNAL);  // wv Bytes hat der Aufruf übernommen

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

bool receiveLine(int socketFd, std::string &line)   // eien line bekommen
{
    line.clear();
    char character;

    while (true)
    {
        ssize_t received = recv(socketFd, &character, 1, 0);    // höhstens einen Byte empfangen

        if (received == -1 && errno == EINTR) // Signal unterbrochen
        {
            continue;
        }

        // 0: Gegenseite hat das Senden beendet.
        // -1: Empfangsfehler.
        if (received <= 0)  // Empfangsfehler
        {
            return false;
        }

        if (character == '\n')
        {
            return true;
        }

        line += character;  // empfangene Zeichen anhängen
    }
}