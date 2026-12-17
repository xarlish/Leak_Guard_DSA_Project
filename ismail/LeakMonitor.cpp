// LeakMonitor.cpp - Member 3 (M. Ismail Ahmed)

#include "LeakMonitor.h"

#include <fstream>

#include "../Member1/MergeSort.h"
#include "../Member1/UserManager.h"
#include "../Member2/ActivityLog.h"
#include "../common/Utils.h"

LeakMonitor::LeakMonitor(ActivityLog& logRef, UserManager& usersRef) : log(logRef), users(usersRef)
{
    historyPosition = history.end();
    nextAlertId = 1;
}

// ===========================================================================
// Risk
// ===========================================================================

void LeakMonitor::recordAccessTime(const std::string& userId, long long time)
{
    recentAccess[userId].enqueue(time);
}

int LeakMonitor::countRecentAccess(const std::string& userId, long long now)
{
    if (recentAccess.count(userId) == 0)
    {
        return 0;
    }
    // Drop the times that are older than 10 minutes, then count what is left.
    recentAccess[userId].removeOlderThan(now - BURST_WINDOW_SECONDS);
    return recentAccess[userId].size();
}

RiskDetails LeakMonitor::riskDetails(const std::string& userId, long long now)
{
    RiskDetails details;

    // Go through the whole activity log and count this user's risky actions.
    std::vector<LogEntry> entries = log.searchLog(userId);
    for (int i = 0; i < (int)entries.size(); i++)
    {
        LogEntry e = entries[i];
        if (e.action == ACTION_DENIED)
        {
            details.deniedAttempts++;
        }
        else if (e.action == ACTION_SHARE)
        {
            if (e.level == Level::Confidential)
            {
                details.confidentialShares++;
            }
            if (e.level == Level::TopSecret)
            {
                details.topSecretShares++;
            }
            if (e.unauthorized)
            {
                details.unauthorizedTransfers++;
            }
        }
        else if (e.action == ACTION_COPY || e.action == ACTION_DOWNLOAD)
        {
            if (e.level == Level::TopSecret)
            {
                details.topSecretCopies++;
            }
        }
    }

    details.recentSensitiveAccesses = countRecentAccess(userId, now);
    if (details.recentSensitiveAccesses > BURST_LIMIT)
    {
        details.burst = true;
    }

    details.score = WEIGHT_DENIED * details.deniedAttempts +
                    WEIGHT_CONFIDENTIAL_SHARE * details.confidentialShares +
                    WEIGHT_TOP_SECRET_SHARE * details.topSecretShares +
                    WEIGHT_TOP_SECRET_COPY * details.topSecretCopies +
                    WEIGHT_UNAUTHORIZED * details.unauthorizedTransfers;
    if (details.burst)
    {
        details.score = details.score + WEIGHT_BURST;
    }
    return details;
}

int LeakMonitor::calculateRisk(const std::string& userId, long long now)
{
    RiskDetails details = riskDetails(userId, now);
    riskScores[userId] = details.score;
    return details.score;
}

void LeakMonitor::checkUser(const std::string& userId, long long now)
{
    int score = calculateRisk(userId, now);

    if (score < RISK_THRESHOLD)
    {
        return;
    }
    // Do not raise a second alert while one is still open for this user.
    if (hasOpenRiskAlert[userId])
    {
        return;
    }
    // After an alert was resolved, only raise a new one if the score went up.
    if (lastAlertScore.count(userId) > 0 && score <= lastAlertScore[userId])
    {
        return;
    }

    std::string name = userId;
    User* user = users.findUser(userId);
    if (user != nullptr)
    {
        name = userId + " (" + user->name + ")";
    }
    std::string message = "Risk score of " + name + " reached " + std::to_string(score) +
                          " (threshold " + std::to_string(RISK_THRESHOLD) + ")";
    raiseAlert("RISK", userId, "-", score, message, now);
    hasOpenRiskAlert[userId] = true;
    lastAlertScore[userId] = score;
}

std::vector<RiskEntry> LeakMonitor::sortByRisk(long long now)
{
    std::vector<RiskEntry> list;
    std::vector<User*> all = users.allUsers();
    for (int i = 0; i < (int)all.size(); i++)
    {
        RiskEntry entry;
        entry.userId = all[i]->id;
        entry.score = calculateRisk(all[i]->id, now);
        list.push_back(entry);
    }
    mergeSortRisk(list);
    return list;
}

// ===========================================================================
// Alerts
// ===========================================================================

void LeakMonitor::raiseAlert(const std::string& type, const std::string& userId,
                             const std::string& docId, int risk, const std::string& message,
                             long long time)
{
    Alert alert;
    alert.id = nextAlertId;
    nextAlertId++;
    alert.type = type;
    alert.userId = userId;
    alert.docId = docId;
    alert.risk = risk;
    alert.time = time;
    alert.message = message;
    alert.status = "PENDING";
    alert.officerId = assignAlert();
    enqueueAlert(alert);
}

std::string LeakMonitor::assignAlert()
{
    return officers.nextOfficer();
}

void LeakMonitor::enqueueAlert(const Alert& alert)
{
    waitingAlerts.push(alert);
}

bool LeakMonitor::processAlert(Alert& processed)
{
    if (waitingAlerts.empty())
    {
        return false;
    }
    // Take the OLDEST waiting alert (first in, first out).
    processed = waitingAlerts.front();
    waitingAlerts.pop();
    processed.status = "PROCESSED";

    // Move it into the history and point the browser at it.
    history.push_back(processed);
    historyPosition = history.end();
    historyPosition--;
    return true;
}

int LeakMonitor::pendingCount()
{
    return (int)waitingAlerts.size();
}

std::vector<Alert> LeakMonitor::pendingAlerts()
{
    // A queue cannot be walked through, so we copy it and empty the copy.
    std::vector<Alert> list;
    std::queue<Alert, std::list<Alert>> copy = waitingAlerts;
    while (!copy.empty())
    {
        list.push_back(copy.front());
        copy.pop();
    }
    return list;
}

std::vector<Alert> LeakMonitor::alertHistory()
{
    std::vector<Alert> list;
    std::list<Alert>::iterator it;
    for (it = history.begin(); it != history.end(); it++)
    {
        list.push_back(*it);
    }
    return list;
}

// ===========================================================================
// Browsing the history (doubly linked list: we can go both ways)
// ===========================================================================

Alert* LeakMonitor::currentAlert()
{
    if (history.empty() || historyPosition == history.end())
    {
        return nullptr;
    }
    return &(*historyPosition);
}

bool LeakMonitor::nextAlert()
{
    if (history.empty())
    {
        return false;
    }
    std::list<Alert>::iterator after = historyPosition;
    after++;
    if (after == history.end())
    {
        return false;   // already at the newest alert
    }
    historyPosition = after;
    return true;
}

bool LeakMonitor::previousAlert()
{
    if (history.empty() || historyPosition == history.begin())
    {
        return false;   // already at the oldest alert
    }
    historyPosition--;
    return true;
}

Alert* LeakMonitor::findAlert(int alertId)
{
    std::list<Alert>::iterator it;
    for (it = history.begin(); it != history.end(); it++)
    {
        if (it->id == alertId)
        {
            return &(*it);
        }
    }
    return nullptr;
}

bool LeakMonitor::setAlertStatus(int alertId, const std::string& status)
{
    Alert* alert = findAlert(alertId);
    if (alert == nullptr)
    {
        return false;
    }
    alert->status = status;
    if (alert->type == "RISK")
    {
        if (status == "RESOLVED")
        {
            hasOpenRiskAlert[alert->userId] = false;
        }
        else
        {
            hasOpenRiskAlert[alert->userId] = true;
        }
    }
    return true;
}

// ===========================================================================
// Officers and users
// ===========================================================================

void LeakMonitor::rebuildOfficers()
{
    std::string current = officers.currentOfficer();
    officers.clear();

    std::vector<std::string> ids = users.idsWithRole(Role::SecurityOfficer);
    for (int i = 0; i < (int)ids.size(); i++)
    {
        User* officer = users.findUser(ids[i]);
        if (officer != nullptr && !officer->blocked)
        {
            officers.addOfficer(ids[i]);
        }
    }
    if (current != "")
    {
        officers.setCurrent(current);   // keep the round robin where it was
    }
}

std::vector<std::string> LeakMonitor::officerOrder()
{
    return officers.allOfficers();
}

void LeakMonitor::removeUser(const std::string& userId)
{
    recentAccess.erase(userId);
    riskScores.erase(userId);
    lastAlertScore.erase(userId);
    hasOpenRiskAlert.erase(userId);
    officers.removeOfficer(userId);
}

// ===========================================================================
// Files
// ===========================================================================

static void writeAlert(std::ofstream& file, const Alert& a)
{
    file << a.id << "|" << a.type << "|" << a.userId << "|" << a.docId << "|" << a.risk << "|"
         << a.time << "|" << a.officerId << "|" << a.status << "|" << a.message << "\n";
}

// File format: id|type|user|doc|risk|time|officer|status|message
// Waiting alerts are written first (in queue order), then the history.
bool LeakMonitor::saveAlerts(const std::string& fileName)
{
    std::ofstream file(fileName);
    if (!file)
    {
        return false;
    }
    std::vector<Alert> waiting = pendingAlerts();
    for (int i = 0; i < (int)waiting.size(); i++)
    {
        writeAlert(file, waiting[i]);
    }
    std::list<Alert>::iterator it;
    for (it = history.begin(); it != history.end(); it++)
    {
        writeAlert(file, *it);
    }
    return true;
}

bool LeakMonitor::loadAlerts(const std::string& fileName)
{
    std::ifstream file(fileName);
    if (!file)
    {
        return false;
    }
    while (!waitingAlerts.empty())
    {
        waitingAlerts.pop();
    }
    history.clear();
    hasOpenRiskAlert.clear();
    lastAlertScore.clear();
    nextAlertId = 1;

    int newestId = 0;
    std::string newestOfficer = "";

    std::string line;
    while (std::getline(file, line))
    {
        if (trim(line).empty() || line[0] == '#')
        {
            continue;
        }
        std::vector<std::string> parts = splitLine(line, '|');
        if (parts.size() < 9)
        {
            continue;
        }
        Alert a;
        a.id = toInt(parts[0]);
        a.type = parts[1];
        a.userId = parts[2];
        a.docId = parts[3];
        a.risk = toInt(parts[4]);
        a.time = toLongLong(parts[5]);
        a.officerId = parts[6];
        a.status = parts[7];
        a.message = parts[8];

        if (a.status == "PENDING")
        {
            waitingAlerts.push(a);
        }
        else
        {
            history.push_back(a);
        }

        // Rebuild the "do not repeat" information for RISK alerts.
        if (a.type == "RISK")
        {
            if (a.status != "RESOLVED")
            {
                hasOpenRiskAlert[a.userId] = true;
            }
            if (lastAlertScore.count(a.userId) == 0 || a.risk > lastAlertScore[a.userId])
            {
                lastAlertScore[a.userId] = a.risk;
            }
        }

        if (a.id >= nextAlertId)
        {
            nextAlertId = a.id + 1;
        }
        if (a.id > newestId)
        {
            newestId = a.id;
            newestOfficer = a.officerId;
        }
    }

    // Point the browser at the newest processed alert.
    historyPosition = history.end();
    if (!history.empty())
    {
        historyPosition--;
    }

    // Continue the round robin after the officer who got the newest alert.
    if (newestOfficer != "")
    {
        officers.setCurrent(newestOfficer);
    }
    return true;
}

void LeakMonitor::clear()
{
    recentAccess.clear();
    riskScores.clear();
    lastAlertScore.clear();
    hasOpenRiskAlert.clear();
    while (!waitingAlerts.empty())
    {
        waitingAlerts.pop();
    }
    history.clear();
    historyPosition = history.end();
    officers.clear();
    nextAlertId = 1;
}
