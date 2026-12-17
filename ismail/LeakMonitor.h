// LeakMonitor.h - Member 3 (M. Ismail Ahmed)
// Feature 6: Leak Detection and Alerts.
//
// Data structures used:
//   CircularQueue (own, array)      each user's recent sensitive-access times
//   std::unordered_map (hash map)   user ID -> risk score, user ID -> queue
//   std::queue on std::list         alerts waiting to be processed (arrival order)
//   std::list (doubly linked list)  history of processed alerts; the officer can
//                                   move forward AND backward through it
//   OfficerRing (own circular list) gives each new alert to the next officer
//   mergeSortRisk                   users sorted by risk, highest first
//
// Risk score of a user (counted from the activity log):
//   5  x denied access attempts
// + 3  x Confidential shares
// + 8  x Top Secret shares
// + 4  x Top Secret copies/downloads
// + 20 x unauthorized transfers
// + 15 if there were more than 5 sensitive accesses in the last 10 minutes (burst)
// An alert is raised when the score reaches 50.

#ifndef LEAK_MONITOR_H
#define LEAK_MONITOR_H

#include <list>
#include <queue>
#include <string>
#include <unordered_map>
#include <vector>

#include "../common/Models.h"
#include "CircularQueue.h"
#include "OfficerRing.h"

class ActivityLog;
class UserManager;

// All the weights are here in one place so they are easy to change.
const int WEIGHT_DENIED = 5;
const int WEIGHT_CONFIDENTIAL_SHARE = 3;
const int WEIGHT_TOP_SECRET_SHARE = 8;
const int WEIGHT_TOP_SECRET_COPY = 4;
const int WEIGHT_UNAUTHORIZED = 20;
const int WEIGHT_BURST = 15;
const int RISK_THRESHOLD = 50;
const int BURST_LIMIT = 5;             // more than 5 accesses...
const int BURST_WINDOW_SECONDS = 600;  // ...in the last 10 minutes

// How a user's score was made up (shown to the officer).
struct RiskDetails
{
    int deniedAttempts = 0;
    int confidentialShares = 0;
    int topSecretShares = 0;
    int topSecretCopies = 0;
    int unauthorizedTransfers = 0;
    int recentSensitiveAccesses = 0;
    bool burst = false;
    int score = 0;
};

class LeakMonitor
{
public:
    LeakMonitor(ActivityLog& log, UserManager& users);

    // ----- risk -----
    void recordAccessTime(const std::string& userId, long long time);
    int countRecentAccess(const std::string& userId, long long now);
    RiskDetails riskDetails(const std::string& userId, long long now);
    int calculateRisk(const std::string& userId, long long now);
    // Recalculates the score and raises a RISK alert if it reached the threshold.
    void checkUser(const std::string& userId, long long now);
    std::vector<RiskEntry> sortByRisk(long long now);

    // ----- alerts -----
    void raiseAlert(const std::string& type, const std::string& userId, const std::string& docId,
                    int risk, const std::string& message, long long time);
    std::string assignAlert();                 // next officer in the circle
    void enqueueAlert(const Alert& alert);
    bool processAlert(Alert& processed);       // takes the oldest waiting alert
    int pendingCount();
    std::vector<Alert> pendingAlerts();
    std::vector<Alert> alertHistory();

    // ----- browsing the history (doubly linked list) -----
    Alert* currentAlert();
    bool nextAlert();
    bool previousAlert();
    Alert* findAlert(int alertId);             // in the history
    bool setAlertStatus(int alertId, const std::string& status);

    // ----- officers and users -----
    void rebuildOfficers();                    // call when officers are added/removed/blocked
    std::vector<std::string> officerOrder();
    void removeUser(const std::string& userId);

    bool saveAlerts(const std::string& fileName);
    bool loadAlerts(const std::string& fileName);
    void clear();

private:
    ActivityLog& log;
    UserManager& users;

    std::unordered_map<std::string, CircularQueue> recentAccess;
    std::unordered_map<std::string, int> riskScores;
    std::unordered_map<std::string, int> lastAlertScore;     // score when the last RISK alert was raised
    std::unordered_map<std::string, bool> hasOpenRiskAlert;  // stops repeated alerts for one user

    std::queue<Alert, std::list<Alert>> waitingAlerts;
    std::list<Alert> history;
    std::list<Alert>::iterator historyPosition;

    OfficerRing officers;
    int nextAlertId;
};

#endif
