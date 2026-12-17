// AccessControl.cpp - Member 2 (Zarlish Nazzad)

#include "AccessControl.h"

#include "../Member1/UserManager.h"
#include "ActivityLog.h"

bool AccessControl::checkAccess(const User& user, const Document& doc)
{
    if (user.blocked)
    {
        return false;
    }
    if (user.clearance >= doc.level)
    {
        return true;
    }
    return false;
}

bool AccessControl::isUnauthorizedTransfer(const User* receiver, const Document& doc)
{
    if (receiver == nullptr)
    {
        return true;   // sending outside the organization is never allowed
    }
    if (receiver->clearance < doc.level)
    {
        return true;
    }
    return false;
}

void AccessControl::denyAccess(ActivityLog& log, const User& user, const Document& doc,
                               const std::string& attemptedAction, long long time)
{
    LogEntry entry;
    entry.time = time;
    entry.userId = user.id;
    entry.docId = doc.id;
    entry.action = ACTION_DENIED;
    entry.level = doc.level;
    entry.target = attemptedAction;
    log.logActivity(entry);
}

bool AccessControl::setClearance(UserManager& users, const std::string& userId, Level level)
{
    User* user = users.findUser(userId);
    if (user == nullptr)
    {
        return false;
    }
    user->clearance = level;
    return true;
}
