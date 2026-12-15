#include "client_input.h"
#include "utils.h"

#include <iostream>
#include <termios.h>
#include <unistd.h>

bool readInput(const std::string &prompt, std::string &text)
{
    std::cout << prompt << std::endl;
    if (!std::getline(std::cin, text))
    {
        return false;
    }

    return true;
}

// Liest das Passwort (nicht angezeigt)
bool readPassword(const std::string &prompt, std::string &password)
{
    std::cout << prompt << std::endl;

    termios oldSettings;
    bool isTerminal = tcgetattr(STDIN_FILENO, &oldSettings) == 0;   // aktuelle Terminaleisntellugnen lesen und in old settigns schreiben

    if (isTerminal)
    {
        termios newSettings = oldSettings;
        newSettings.c_lflag &= ~ECHO;   // ECHO Flag ausschalten, also die Anzeige getippter Zeichen
        tcsetattr(STDIN_FILENO, TCSANOW, &newSettings); // geänderte Einstellungen übernehmen
    }

    bool ok = true;

    if (!std::getline(std::cin, password))
    {
        ok = false;
    }

    if (isTerminal)
    {
        tcsetattr(STDIN_FILENO, TCSANOW, &oldSettings); // alte Einstellungen wiederhergestellt
        std::cout << '\n';
    }

    return ok;
}

// Benutzernamen: 1 bis 8 Zeichen, nur a-z und 0-9
bool readUsername(const std::string &prompt, std::string &username)
{
    while (readInput(prompt, username))
    {
        if (isValidUsername(username))
        {
            return true;
        }

        std::cout << "Bitte 1 bis 8 Zeichen verwenden: a-z und 0-9.\n";
    }

    return false;
}