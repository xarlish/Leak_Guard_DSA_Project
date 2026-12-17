// AccessControl.h - Member 2 (Zarlish Nazzad)
// Feature 3: Access Control.
//
// Access rule: a user may view, copy or download a document only if
//              clearance >= document security level (and the user is not blocked).
// Unauthorized transfer: the receiver's clearance is lower than the document's
//              level, or the receiver is EXTERNAL.
// Every check is a simple comparison: O(1).

#ifndef ACCESS_CONTROL_H
#define ACCESS_CONTROL_H

#include <string>

#include "../common/Models.h"

class ActivityLog;
class UserManager;

class AccessControl
{
public:
    static bool checkAccess(const User& user, const Document& doc);

    // receiver == nullptr means the receiver is EXTERNAL.
    static bool isUnauthorizedTransfer(const User* receiver, const Document& doc);

    // Writes a DENIED entry to the log for a refused attempt.
    static void denyAccess(ActivityLog& log, const User& user, const Document& doc,
                           const std::string& attemptedAction, long long time);

    static bool setClearance(UserManager& users, const std::string& userId, Level level);
};

#endif
