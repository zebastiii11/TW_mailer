#include "auth.h"

#include <ctime>
#include <fstream>
#include <iostream>
#include <ldap.h>
#include <map>
#include <mutex>

static std::string blacklistFile;
static std::map<std::string, int> failedAttempts;
static std::map<std::string, std::time_t> blockedUntil;

static std::mutex authMutex;

// Prueft Benutzername und Passwort am LDAP-Server der FH
static bool checkCredentials(const std::string &username, const std::string &password)
{
    // Ein leeres Passwort waere ein anonymer Bind und wuerde immer klappen
    if (username.empty() || password.empty())
    {
        return false;
    }

    LDAP *ldap;

    if (ldap_initialize(&ldap, "ldap://ldap.technikum-wien.at:389") != LDAP_SUCCESS)
    {
        return false;
    }

    int version = LDAP_VERSION3;
    ldap_set_option(ldap, LDAP_OPT_PROTOCOL_VERSION, &version);

    std::string userDn = "uid=" + username + ",ou=people,dc=technikum-wien,dc=at";

    berval credentials;
    credentials.bv_val = const_cast<char *>(password.c_str());
    credentials.bv_len = password.size();

    // Zuerst Verbindung verschluesseln, dann mit Benutzer und Passwort anmelden
    int result = ldap_start_tls_s(ldap, nullptr, nullptr);

    if (result == LDAP_SUCCESS)
    {
        result = ldap_sasl_bind_s(ldap, userDn.c_str(), LDAP_SASL_SIMPLE, &credentials, nullptr, nullptr, nullptr);
    }

    if (result != LDAP_SUCCESS)
    {
        std::cerr << "LDAP fehlgeschlagen fuer " << username << ": " << ldap_err2string(result) << '\n';
    }

    ldap_unbind_ext_s(ldap, nullptr, nullptr);
    return result == LDAP_SUCCESS;
}

// Laedt gespeicherte Sperren, wird beim Start vor allen Threads aufgerufen
void initBlacklist(const std::string &path)
{
    blacklistFile = path;

    std::ifstream file(path);
    std::string ip;
    std::time_t until;

    while (file >> ip >> until)
    {
        blockedUntil[ip] = until;
    }
}

// Schreibt alle noch aktiven Sperren in die Datei, nur mit gesperrtem Mutex aufrufen
static void saveBlacklist()
{
    std::ofstream file(blacklistFile);
    std::time_t now = std::time(nullptr);

    for (const auto &[ip, until] : blockedUntil)
    {
        if (until > now)
        {
            file << ip << ' ' << until << '\n';
        }
    }
}

static bool isBlocked(const std::string &ip)
{
    std::lock_guard<std::mutex> lock(authMutex);

    return blockedUntil.count(ip) > 0 && blockedUntil[ip] > std::time(nullptr);
}

// Zaehlt Fehlversuche pro Benutzer und IP, nach 3 wird die IP fuer 60 Sekunden gesperrt
static void recordResult(const std::string &ip, const std::string &username, bool success)
{
    std::lock_guard<std::mutex> lock(authMutex);

    std::string key = ip + " " + username;

    if (success)
    {
        failedAttempts.erase(key);
        return;
    }

    failedAttempts[key]++;

    if (failedAttempts[key] >= 3)
    {
        failedAttempts.erase(key);
        blockedUntil[ip] = std::time(nullptr) + 60;
        saveBlacklist();
        std::cout << "IP gesperrt: " << ip << std::endl;
    }
}

bool tryLogin(const std::string &ip, const std::string &username, const std::string &password)
{
    if (isBlocked(ip))
    {
        return false;
    }

    // LDAP ausserhalb des Mutex, damit andere Clients nicht auf den Server warten muessen
    bool success = checkCredentials(username, password);
    recordResult(ip, username, success);
    return success;
}