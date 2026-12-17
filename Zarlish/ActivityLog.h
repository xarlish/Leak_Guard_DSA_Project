// ActivityLog.h - Member 2 (Zarlish Nazzad)
// Feature 5: Activity Logging.
//
// Data structure: std::forward_list (a singly linked list).
// Adding at the END of a singly linked list normally means walking the whole
// list (O(n)). We avoid that by remembering where the last entry is, and
// inserting right after it: O(1) for every new log entry.
//
// Searching the log is linear: O(L) where L = number of entries.

#ifndef ACTIVITY_LOG_H
#define ACTIVITY_LOG_H

#include <forward_list>
#include <string>
#include <vector>

#include "../common/Models.h"

class ActivityLog
{
public:
    ActivityLog();

    void logActivity(const LogEntry& entry);                      // O(1)
    std::vector<LogEntry> searchLog(const std::string& userId);   // one user's entries, O(L)
    std::vector<LogEntry> searchByDocument(const std::string& docId);
    std::vector<LogEntry> sortUserLog(const std::string& userId);  // grouped by document (insertion sort)
    std::vector<LogEntry> allEntries();                            // whole log, oldest first
    int count();

    void printEntries(const std::vector<LogEntry>& entries);
    std::string describe(const LogEntry& entry);

    bool saveLog(const std::string& fileName);
    bool loadLog(const std::string& fileName);
    void clear();

private:
    std::forward_list<LogEntry> entries;
    std::forward_list<LogEntry>::iterator lastEntry;   // where the newest entry is
    int size;
};

#endif
