// OfficerActions.h - Member 3 (M. Ismail Ahmed)
// Feature 8: Officer Actions.
//
// Block / unblock users and resolve alerts.
// Each officer has an UNDO stack built on an array:
//   std::stack<OfficerAction, std::vector<OfficerAction>>
// Undo pops the last action and does the opposite:
//   block   -> unblock
//   unblock -> block
//   resolve -> alert goes back to PROCESSED
// Push and pop are O(1).
//
// The undo stacks live only while the program runs (they are not saved).

#ifndef OFFICER_ACTIONS_H
#define OFFICER_ACTIONS_H

#include <stack>
#include <string>
#include <unordered_map>
#include <vector>

#include "../common/Models.h"

class UserManager;
class LeakMonitor;
class ActivityLog;

struct OfficerAction
{
    std::string type;      // BLOCK, UNBLOCK or RESOLVE
    std::string userId;    // user that was blocked/unblocked
    int alertId = 0;       // alert that was resolved
};

class OfficerActions
{
public:
    OfficerActions(UserManager& users, LeakMonitor& monitor, ActivityLog& log);

    ActionResult blockUser(const User& actor, const std::string& userId);
    ActionResult unblockUser(const User& actor, const std::string& userId);
    ActionResult resolveAlert(const User& actor, int alertId);
    ActionResult undoAction(const User& actor);
    int undoCount(const std::string& officerId);
    void clear();

private:
    UserManager& users;
    LeakMonitor& monitor;
    ActivityLog& log;

    // One undo stack per officer: officer ID -> stack of his/her actions.
    std::unordered_map<std::string, std::stack<OfficerAction, std::vector<OfficerAction>>> undoStacks;

    ActionResult changeBlock(const User& actor, const std::string& userId, bool block,
                             bool rememberForUndo);
    void writeLog(const std::string& actorId, const std::string& action, const std::string& docId,
                  const std::string& target);
};

#endif
