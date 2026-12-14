#include "commands.h"
#include "mailbox.h"
#include "utils.h"
#include "auth.h"
#include <arpa/inet.h>
#include <cstdio>
#include <iostream>
#include <string>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

// Erstellt einen TCP-Socket, der auf allen Schnittstellen am Port lauscht
int createServerSocket(int port)
{
    int serverFd = socket(AF_INET, SOCK_STREAM, 0);

    if (serverFd == -1)
    {
        std::perror("socket");
        return -1;
    }

    // Port nach einem Neustart sofort wieder verwenden
    int reuse = 1;
    setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(port);

    if (bind(serverFd, (sockaddr *)&address, sizeof(address)) == -1 ||
        listen(serverFd, 5) == -1)
    if (bind(serverFd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == -1 || listen(serverFd, 5) == -1)
    {
        std::perror("bind/listen");
        close(serverFd);
        return -1;
    }

    return serverFd;
}

// Läuft in einem eigenen Thread, ein Thread pro Client
// Läuft in einem eigenen Thread, ein Thread pro Client
static void runClient(int clientFd, std::string clientIp)
{
    handleClient(clientFd, clientIp);

    close(clientFd);
    std::cout << "Client getrennt: " << clientIp << std::endl;
}

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        std::cerr << "Aufruf: " << argv[0] << " <port> <mail-spool-verzeichnis>\n";
        return 1;
    }

    int port;

    if (!parseNumber(argv[1], 1, 65535, port))
    {
        std::cerr << "Ungueltiger Port: erlaubt sind 1 bis 65535.\n";
        return 1;
    }

    if (!initMailbox(argv[2]))
    {
        std::cerr << "Mail-Spool-Verzeichnis konnte nicht angelegt werden.\n";
        return 1;
    }

    initBlacklist(std::string(argv[2]) + "/blacklist.txt");

    int serverFd = createServerSocket(port);

    if (serverFd == -1)
    {
        return 1;
    }

    std::cout << "Server laeuft auf Port " << port << "." << std::endl;

    while (true)
    {
        sockaddr_in clientAddress{};
        socklen_t addressLength = sizeof(clientAddress);
        int clientFd = accept(serverFd, (sockaddr *)&clientAddress, &addressLength);

        if (clientFd == -1)
        {
            std::perror("accept");
            continue;
        }

        char clientIp[INET_ADDRSTRLEN] = "unbekannt";
        inet_ntop(AF_INET, &clientAddress.sin_addr, clientIp, sizeof(clientIp));
        std::cout << "Client verbunden: " << clientIp << std::endl;

        // detach: der Thread laeuft alleine weiter, main wartet sofort auf den naechsten Client
        std::thread clientThread(runClient, clientFd, std::string(clientIp));
        clientThread.detach();
    }
}