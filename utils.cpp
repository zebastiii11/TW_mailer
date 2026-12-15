#include "utils.h"

// Prüft eine ganze Zahl innerhalb des erlaubten Bereichs
bool parseNumber(const std::string &text, int minimum, int maximum, int &number)
{
    if (text.empty())
    {
        return false;
    }

    int result = 0;

    for (char character : text)
    {
        if (character < '0' || character > '9')
        {
            return false;
        }

        int digit = character - '0';

        //checken ob über maximum, overflow protected (nicht speichern)
        if (result > (maximum - digit) / 10)
        {
            return false;
        }

        result = result * 10 + digit;
    }

    if (result < minimum)
    {
        return false;
    }

    number = result;
    return true;
}

// Benutzernamen: 1 bis 8 Zeichen, nur a-z und 0-9
bool isValidUsername(const std::string &username)
{
    if (username.empty() || username.size() > 8)
    {
        return false;
    }

    for (char character : username)
    {
        if (!((character >= 'a' && character <= 'z') || (character >= '0' && character <= '9')))
        {
            return false;
        }
    }

    return true;
}