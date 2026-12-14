#include "client_input.h"
#include "utils.h"

#include <iostream>

bool readInput(const std::string &prompt, std::string &text)
{
    std::cout << prompt << std::endl;
    if (!std::getline(std::cin, text))
    {
        return false;
    }

    return true;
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