#include "client_commands.h"
#include "client_input.h"
#include "socket_utils.h"
#include "utils.h"

#include <arpa/inet.h>
#include <cstdio>
#include <iostream>
#include <string>
#include <sys/socket.h>
#include <unistd.h>


int main(int argc, char *argv[])
{
    // IP-Adresse und Port aus dem Programmaufruf einlesen
    if (argc != 3)
    {
        std::cerr << "Aufruf: " << argv[0] << " <ip> <port>\n";
        return 1;
    }

    int port;

    if (!parseNumber(argv[2], 1, 65535, port))  // Port prüfen
    {
        std::cerr << "Ungueltiger Port: erlaubt sind 1 bis 65535.\n";
        return 1;
    }

    // Serveradresse vorbereiten
    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET; // Adressfamilie verwendet IPv4
    serverAddress.sin_port = htons(port);   // sin_port speichert Zielport und htons() wandelt in Netzwerk Byte Reihenfolge um

    if (inet_pton(AF_INET, argv[1], &serverAddress.sin_addr) != 1)  //IP Adresse in binäre Darstellung umwandeln nach serverAddress.sin_addr
    {
        std::cerr << "Ungueltige IPv4-Adresse.\n";
        return 1;
    }

    // TCP-Socket erstellen.
    int socketFd = socket(AF_INET, SOCK_STREAM, 0); // AF_INET - ipv4;

    if (socketFd == -1)
    {
        std::perror("socket");
        return 1;
    }

    // Verbindung zum Server herstellen.
    if (connect(socketFd, (sockaddr *)&serverAddress, sizeof(serverAddress)) == -1)
    {
        std::perror("connect");
        close(socketFd);
        return 1;
    }

    std::cout << "Verbunden. Befehle: LOGIN, SEND, LIST, READ, DEL, QUIT\n";

    std::string command;
    int exitCode = 0;

    // Befehle einlesen und die passende Funktion aufrufen
    while (true)
    {
        if (!readInput("Befehl: ", command) || command == "QUIT")
        {
            if (!sendAll(socketFd, "QUIT\n"))
            {
                std::cerr << "QUIT konnte nicht gesendet werden.\n";
                exitCode = 1;
            }

            break;
        }

        bool success;

        if (command == "LOGIN")
        {
            success = login(socketFd);
        }
        else if (command == "SEND")
        {
            success = sendMessage(socketFd);
        }
        else if (command == "LIST")
        {
            success = listMessages(socketFd);
        }
        else if (command == "READ" || command == "DEL")
        {
            success = readOrDeleteMessage(socketFd, command);
        }
        else
        {
            std::cout << "Unbekannter Befehl. Erlaubt: " << "LOGIN, SEND, LIST, READ, DEL, QUIT\n";
            continue;
        }

        if (!success)
        {
            // Bei Eingabeende nach Möglichkeit sauber abmelden
            if (std::cin.eof()) // noch QUIT senden
            {
                if (!sendAll(socketFd, "QUIT\n"))
                {
                    std::cerr << "QUIT konnte nicht gesendet werden.\n";
                    exitCode = 1;
                }
            }
            else
            {
                std::cerr << "Fehler bei Eingabe, Verbindung " << "oder Serverantwort.\n";
                exitCode = 1;
            }

            break;
        }
    }

    // Verbindung schliessen und Programm beenden
    close(socketFd);
    return exitCode;
}