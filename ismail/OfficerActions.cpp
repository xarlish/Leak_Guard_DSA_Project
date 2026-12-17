// OfficerActions.cpp - Member 3 (M. Ismail Ahmed)

#include "OfficerActions.h"

#include "../Member1/UserManager.h"
#include "../Member2/ActivityLog.h"
#include "../common/Utils.h"
#include "LeakMonitor.h"

OfficerActions::OfficerActions(UserManager& usersRef, LeakMonitor& monitorRef, ActivityLog& logRef)
    : users(usersRef), monitor(monitorRef), log(logRef)
{
}

void OfficerActions::writeLog(const std::string& actorId, const std::string& action,
                              const std::string& docId, const std::string& target)
{
    LogEntry entry;
    entry.time = currentTime();
    entry.userId = actorId;
    entry.docId = docId;
    entry.action = action;
    entry.target = target;
    log.logActivity(entry);
}

// Blocks (block = true) or unblocks (block = false) a user.
ActionResult OfficerActions::changeBlock(const User& actor, const std::string& userText,
                                         bool block, bool rememberForUndo)
{
    ActionResult result;
    std::string userId = toUpperCase(trim(userText));
    User* target = users.findUser(userId);

    if (target == nullptr)
    {
        result.message = "No user with ID " + userId + ".";
        return result;
    }
    if (target->id == actor.id)
    {
        result.message = "You cannot block or unblock yourself.";
        return result;
    }
    if (target->role == Role::Admin && actor.role != Role::Admin)
    {
        result.message = "A Security Officer cannot block or unblock an Admin.";
        return result;
    }
    if (block && target->blocked)
    {
        result.message = userId + " is already blocked.";
        return result;
    }
    if (!block && !target->blocked)
    {
        result.message = userId + " is not blocked.";
        return result;
    }

    target->blocked = block;
    std::string action = ACTION_UNBLOCK;
    if (block)
    {
        action = ACTION_BLOCK;
    }
    writeLog(actor.id, action, "-", userId);

    // A blocked officer should not receive new alerts.
    if (target->role == Role::SecurityOfficer)
    {
        monitor.rebuildOfficers();
    }

    // Only Security Officers have undo (see the privileges table).
    if (rememberForUndo && actor.role == Role::SecurityOfficer)
    {
        OfficerAction done;
        done.type = action;
        done.userId = userId;
        undoStacks[actor.id].push(done);
    }

    result.ok = true;
    if (block)
    {
        result.message = userId + " (" + target->name + ") is now BLOCKED and cannot log in.";
    }
    else
    {
        result.message = userId + " (" + target->name + ") is now unblocked.";
    }
    return result;
}

ActionResult OfficerActions::blockUser(const User& actor, const std::string& userId)
{
    return changeBlock(actor, userId, true, true);
}

ActionResult OfficerActions::unblockUser(const User& actor, const std::string& userId)
{
    return changeBlock(actor, userId, false, true);
}

ActionResult OfficerActions::resolveAlert(const User& actor, int alertId)
{
    ActionResult result;
    Alert* alert = monitor.findAlert(alertId);
    if (alert == nullptr)
    {
        result.message = "Alert #" + std::to_string(alertId) +
                         " is not in the history. Process it from the queue first.";
        return result;
    }
    if (alert->status == "RESOLVED")
    {
        result.message = "Alert #" + std::to_string(alertId) + " is already resolved.";
        return result;
    }

    std::string docId = alert->docId;
    monitor.setAlertStatus(alertId, "RESOLVED");
    writeLog(actor.id, ACTION_RESOLVE, docId, "alert #" + std::to_string(alertId));

    OfficerAction done;
    done.type = ACTION_RESOLVE;
    done.alertId = alertId;
    undoStacks[actor.id].push(done);

    result.ok = true;
    result.message = "Alert #" + std::to_string(alertId) + " resolved.";
    return result;
}

ActionResult OfficerActions::undoAction(const User& actor)
{
    ActionResult result;
    if (undoStacks[actor.id].empty())
    {
        result.message = "Nothing to undo.";
        return result;
    }

    // Take the most recent action off the top of the stack.
    OfficerAction last = undoStacks[actor.id].top();
    undoStacks[actor.id].pop();

    // Do the opposite action (without pushing it onto the stack again).
    if (last.type == ACTION_BLOCK)
    {
        result = changeBlock(actor, last.userId, false, false);
    }
    else if (last.type == ACTION_UNBLOCK)
    {
        result = changeBlock(actor, last.userId, true, false);
    }
    else
    {
        result.ok = monitor.setAlertStatus(last.alertId, "PROCESSED");
        result.message = "Alert #" + std::to_string(last.alertId) + " is open again (PROCESSED).";
    }

    if (result.ok)
    {
        writeLog(actor.id, ACTION_UNDO, "-", last.type);
        result.message = "Undo " + last.type + ": " + result.message;
    }
    else
    {
        result.message = "Could not undo " + last.type + ": " + result.message;
    }
    return result;
}

int OfficerActions::undoCount(const std::string& officerId)
{
    if (undoStacks.count(officerId) == 0)
    {
        return 0;
    }
    return (int)undoStacks[officerId].size();
}

void OfficerActions::clear()
{
    undoStacks.clear();
}
