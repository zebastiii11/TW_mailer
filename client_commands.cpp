#include "client_commands.h"
#include "client_input.h"
#include "socket_utils.h"
#include "utils.h"

#include <climits>
#include <iostream>

// true bedeutet: gültige Antwort gelesen, auch wenn sie ERR lautet.
// false bedeutet: Verbindungsfehler oder unerwartete Antwort.
bool receiveStatus(int socketFd)
{
    std::string response;

    if (!receiveLine(socketFd, response))
    {
        return false;
    }

    if (response != "OK" && response != "ERR")
    {
        std::cerr << "Unerwartete Serverantwort: " << response << '\n';
        return false;
    }

    std::cout << response << '\n';
    return true;
}

// Meldet einen Benutzer am Server an
bool login(int socketFd)
{
    std::string username;
    std::string password;

    if (!readUsername("Benutzername: ", username))
    {
        return false;
    }

    if (!readPassword("Passwort: ", password))
    {
        return false;
    }

    std::string request = "LOGIN\n" + username + "\n" + password + "\n";

    if (!sendAll(socketFd, request))
    {
        return false;
    }

    return receiveStatus(socketFd);
}

// Erfasst eine Nachricht und sendet sie an den Server, Der Absender wird vom Server aus der Sitzung übernommen
bool sendMessage(int socketFd)
{
    std::string receiver;
    std::string subject;
    std::string line;

    if (!readUsername("Empfänger: ", receiver)) // Benutzernamen des Empfängers einlesen
    {
        return false;
    }

    while (true)
    {
        if (!readInput("Betreff (max. 80 Zeichen): ", subject))
        {
            return false;
        }

        if (subject.size() <= 80)
        {
            break;
        }

        std::cout << "Der Betreff ist zu lang.\n";
    }

    std::string request = "SEND\n" + receiver + "\n" + subject + "\n";

    std::cout << "Nachricht eingeben. Ein einzelner Punkt beendet die Eingabe.\n";

    while (true)
    {
        if (!std::getline(std::cin, line))
        {
            return false;
        }

        request += line + "\n";

        if (line == ".")
        {
            break;
        }
    }

    if (!sendAll(socketFd, request))
    {
        return false;
    }

    return receiveStatus(socketFd);
}

// Fordert die Betreffzeilen aller Nachrichten des angemeldeten Benutzers an
bool listMessages(int socketFd)
{
    std::string line;

    if (!sendAll(socketFd, "LIST\n"))
    {
        return false;
    }

    if (!receiveLine(socketFd, line))
    {
        return false;
    }

    // ERR = nicht angemeldet, Sitzung bleibt offen
    if (line == "ERR")
    {
        std::cout << "ERR\n";
        return true;
    }

    int count;

    parseNumber(line, 0, INT_MAX, count);

    std::cout << count << " Nachricht(en)\n";

    for (int index = 0; index < count; ++index) // jede line ausgeben
    {
        if (!receiveLine(socketFd, line))
        {
            return false;
        }

        std::cout << index + 1 << ": " << line << '\n';
    }

    return true;
}

// READ und DEL benötigen nur die Nachrichtennummer, der Benutzer wird vom Server aus der Sitzung übernommen
bool readOrDeleteMessage(int socketFd, const std::string &command)
{
    std::string numberText;
    std::string line;

    int number;

    while (true)
    {
        if (!readInput("Nachrichtennummer (ab 1): ", numberText))   // Nummer einlesen und prüfen
        {
            return false;
        }

        if (parseNumber(numberText, 1, INT_MAX, number))    // prüft ob gültige Zahl
        {
            break;
        }

        std::cout << "Bitte eine gueltige positive Zahl eingeben.\n";
    }

    std::string request = command + "\n" + std::to_string(number) + "\n";

    if (!sendAll(socketFd, request))
    {
        return false;
    }

    if (command == "DEL")
    {
        return receiveStatus(socketFd);
    }

    // Ab hier wird die Antwort auf READ verarbeitet
    if (!receiveLine(socketFd, line))
    {
        return false;
    }

    if (line == "ERR")
    {
        std::cout << "ERR\n";
        return true;
    }

    if (line != "OK")
    {
        std::cerr << "Unerwartete Serverantwort: " << line << '\n';
        return false;
    }

    std::cout << "OK\n";

    // Zuerst Absender, Empfaenger und Betreff empfangen
    for (int field = 0; field < 3; ++field)
    {
        if (!receiveLine(socketFd, line))
        {
            return false;
        }

        std::cout << line << '\n';
    }

    // Danach den Nachrichtentext bis zur Punktzeile empfangen
    while (receiveLine(socketFd, line))
    {
        if (line == ".")
        {
            return true;
        }

        std::cout << line << '\n';
    }

    return false;
}