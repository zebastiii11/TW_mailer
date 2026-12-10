#include "mailbox.h"
#include "utils.h"

#include <algorithm>
#include <climits>
#include <mutex>

namespace fs = std::filesystem;

static fs::path spoolDirectory;
static int tempCounter = 0;

// Schuetzt das Spool-Verzeichnis, wenn mehrere Threads gleichzeitig zugreifen
static std::mutex mailboxMutex;

bool initMailbox(const std::string &directory)
{
    std::error_code error;
    spoolDirectory = directory;
    fs::create_directories(spoolDirectory, error);
    return !error;
}

// Alle .msg Dateien eines Benutzers, sortiert nach Nummer
static std::vector<fs::path> getMessageFiles(const std::string &user)
{
    std::vector<fs::path> files;
    std::error_code error;

    for (const fs::directory_entry &entry : fs::directory_iterator(spoolDirectory / user, error))
    {
        if (entry.path().extension() == ".msg")
        {
            files.push_back(entry.path());
        }
    }

    // Alle Namen haben 10 Stellen, daher ist alphabetisch gleich numerisch
    std::sort(files.begin(), files.end());
    return files;
}

std::vector<std::string> listSubjects(const std::string &user)
{
    std::lock_guard<std::mutex> lock(mailboxMutex);

    std::vector<std::string> subjects;

    for (const fs::path &path : getMessageFiles(user))
    {
        std::ifstream file(path);
        std::string line;

        // Zeile 1 Absender, Zeile 2 Empfaenger, Zeile 3 Betreff
        std::getline(file, line);
        std::getline(file, line);
        std::getline(file, line);

        subjects.push_back(line);
    }

    return subjects;
}

bool openMessage(const std::string &user, int number, std::ifstream &file)
{
    std::lock_guard<std::mutex> lock(mailboxMutex);

    std::vector<fs::path> files = getMessageFiles(user);

    if (number < 1 || number > files.size())
    {
        return false;
    }

    file.open(files[number - 1]);
    return file.is_open();
}

bool deleteMessage(const std::string &user, int number)
{
    std::lock_guard<std::mutex> lock(mailboxMutex);

    std::vector<fs::path> files = getMessageFiles(user);

    if (number < 1 || number > files.size())
    {
        return false;
    }

    std::error_code error;
    return fs::remove(files[number - 1], error);
}

// Neue Nachricht zuerst in eine .tmp Datei schreiben
bool startMessage(const std::string &receiver, std::ofstream &file, fs::path &tempPath)
{
    std::lock_guard<std::mutex> lock(mailboxMutex);

    fs::path inbox = spoolDirectory / receiver;
    std::error_code error;
    fs::create_directories(inbox, error);

    if (error)
    {
        return false;
    }

    tempCounter++;
    tempPath = inbox / (std::to_string(tempCounter) + ".tmp");
    file.open(tempPath);
    return file.is_open();
}

// Fertige .tmp Datei bekommt die naechste freie Nummer
bool finishMessage(const std::string &receiver, const fs::path &tempPath)
{
    std::lock_guard<std::mutex> lock(mailboxMutex);

    std::vector<fs::path> files = getMessageFiles(receiver);
    int lastNumber = 0;

    if (!files.empty() && !parseNumber(files.back().stem().string(), 0, INT_MAX - 1, lastNumber))
    {
        return false;
    }

    std::string name = std::to_string(lastNumber + 1);
    name.insert(0, 10 - name.size(), '0');

    std::error_code error;
    fs::rename(tempPath, spoolDirectory / receiver / (name + ".msg"), error);
    return !error;
}

void discardMessage(const fs::path &tempPath)
{
    std::error_code error;
    fs::remove(tempPath, error);
}