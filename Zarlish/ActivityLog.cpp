#include "ActivityLog.h"

#include <fstream>
#include <iostream>

#include "../common/Utils.h"
#include "SimpleSorts.h"

ActivityLog::ActivityLog()
{
    // before_begin() is the position just before the first element.
    // When the list is empty, the "last entry" is that position.
    lastEntry = entries.before_begin();
    size = 0;
}

void ActivityLog::logActivity(const LogEntry& entry)
{
    // Insert right after the last entry and remember the new last entry. O(1).
    lastEntry = entries.insert_after(lastEntry, entry);
    size++;
}

std::vector<LogEntry> ActivityLog::searchLog(const std::string& userId)
{
    std::vector<LogEntry> result;
    std::forward_list<LogEntry>::iterator it = entries.begin();
    while (it != entries.end())
    {
        if (it->userId == userId)
        {
            result.push_back(*it);
        }
        it++;
    }
    return result;
}

std::vector<LogEntry> ActivityLog::searchByDocument(const std::string& docId)
{
    std::vector<LogEntry> result;
    std::forward_list<LogEntry>::iterator it = entries.begin();
    while (it != entries.end())
    {
        if (it->docId == docId)
        {
            result.push_back(*it);
        }
        it++;
    }
    return result;
}

std::vector<LogEntry> ActivityLog::sortUserLog(const std::string& userId)
{
    std::vector<LogEntry> mine = searchLog(userId);   // already in time order
    insertionSortByDocument(mine);
    return mine;
}

std::vector<LogEntry> ActivityLog::allEntries()
{
    std::vector<LogEntry> result;
    std::forward_list<LogEntry>::iterator it = entries.begin();
    while (it != entries.end())
    {
        result.push_back(*it);
        it++;
    }
    return result;
}

int ActivityLog::count()
{
    return size;
}

// Makes a short sentence for one log entry, e.g. "SHARE to E04 [UNAUTHORIZED]".
std::string ActivityLog::describe(const LogEntry& entry)
{
    std::string text = entry.action;
    if (entry.action == ACTION_SHARE)
    {
        text = text + " to " + entry.target;
        if (entry.unauthorized)
        {
            text = text + "  [UNAUTHORIZED]";
        }
        else
        {
            text = text + "  [authorized]";
        }
    }
    else if (entry.action == ACTION_DENIED)
    {
        text = text + " (tried to " + entry.target + ")";
    }
    else if (entry.target != "-")
    {
        text = text + " " + entry.target;
    }
    return text;
}

void ActivityLog::printEntries(const std::vector<LogEntry>& list)
{
    if (list.empty())
    {
        std::cout << "  (no log entries)\n";
        return;
    }
    std::cout << "  " << padRight("Time", 17) << padRight("User", 7) << padRight("Doc", 5)
              << padRight("Level", 13) << "Action\n";
    std::cout << "  " << std::string(72, '-') << "\n";

    for (int i = 0; i < (int)list.size(); i++)
    {
        LogEntry e = list[i];
        std::string level = "-";
        if (e.docId != "-")
        {
            level = levelName(e.level);
        }
        std::cout << "  " << padRight(formatTime(e.time), 17) << padRight(e.userId, 7)
                  << padRight(e.docId, 5) << padRight(level, 13) << describe(e) << "\n";
    }
}

// File format, one entry per line:
// time|user|doc|action|level|target|unauthorized
bool ActivityLog::saveLog(const std::string& fileName)
{
    std::ofstream file(fileName);
    if (!file)
    {
        return false;
    }
    std::forward_list<LogEntry>::iterator it = entries.begin();
    while (it != entries.end())
    {
        int unauthorized = 0;
        if (it->unauthorized)
        {
            unauthorized = 1;
        }
        file << it->time << "|" << it->userId << "|" << it->docId << "|" << it->action << "|"
             << levelToNumber(it->level) << "|" << it->target << "|" << unauthorized << "\n";
        it++;
    }
    return true;
}

bool ActivityLog::loadLog(const std::string& fileName)
{
    std::ifstream file(fileName);
    if (!file)
    {
        return false;
    }
    clear();
    std::string line;
    while (std::getline(file, line))
    {
        if (trim(line).empty() || line[0] == '#')
        {
            continue;
        }
        std::vector<std::string> parts = splitLine(line, '|');
        if (parts.size() < 7)
        {
            continue;
        }
        LogEntry e;
        e.time = toLongLong(parts[0]);
        e.userId = parts[1];
        e.docId = parts[2];
        e.action = parts[3];
        e.level = numberToLevel(toInt(parts[4]));
        e.target = parts[5];
        e.unauthorized = (parts[6] == "1");
        logActivity(e);
    }
    return true;
}

void ActivityLog::clear()
{
    entries.clear();
    lastEntry = entries.before_begin();
    size = 0;
}
