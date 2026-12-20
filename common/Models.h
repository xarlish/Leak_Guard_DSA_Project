// Models.h
// The shared records (structs) that every member uses.
// Do not make another copy of these structs in your own folder.

#ifndef MODELS_H
#define MODELS_H

#include <string>

// ---------------------------------------------------------------------------
// Roles and security levels
// ---------------------------------------------------------------------------

enum class Role
{
    Admin,
    SecurityOfficer,
    Employee
};

// Levels are stored as numbers (0 to 3) so a user's clearance can be compared
// directly with a document's security level.
enum class Level
{
    Public = 0,
    Internal = 1,
    Confidential = 2,
    TopSecret = 3
};

// Special node in the transfer graph that means "anyone outside the
// organization". It is not a real user and cannot log in.
const std::string EXTERNAL_ID = "EXTERNAL";

// Used as the user of log entries that the system writes by itself.
const std::string SYSTEM_ID = "SYSTEM";

// Name of the top (root) node of the department tree.
const std::string ORG_ROOT = "Organization";

// Names of the actions written to the activity log.
const std::string ACTION_VIEW = "VIEW";
const std::string ACTION_COPY = "COPY";
const std::string ACTION_DOWNLOAD = "DOWNLOAD";
const std::string ACTION_SHARE = "SHARE";
const std::string ACTION_DENIED = "DENIED";
const std::string ACTION_BLOCK = "BLOCK";
const std::string ACTION_UNBLOCK = "UNBLOCK";
const std::string ACTION_RESOLVE = "RESOLVE";
const std::string ACTION_MARK_LEAKED = "MARK_LEAKED";
const std::string ACTION_UNDO = "UNDO";

// ---------------------------------------------------------------------------
// Records
// ---------------------------------------------------------------------------

struct User
{
    std::string id;
    std::string name;
    Role role = Role::Employee;
    std::string department;
    Level clearance = Level::Public;
    unsigned long long passwordHash = 0;  // we never store the plain password
    bool blocked = false;
};

struct Document
{
    std::string id;
    std::string title;
    std::string ownerId;
    Level level = Level::Public;
    bool leaked = false;
    std::string foundHolder;   // who was found holding it (a user ID or EXTERNAL)
    long long leakedAt = 0;    // time it was marked as leaked
};

struct LogEntry
{
    long long time = 0;
    std::string userId;             // who did the action
    std::string docId = "-";        // "-" when the action is not about a document
    std::string action;             // one of the ACTION_... names above
    Level level = Level::Public;    // the document's level (used for the risk score)
    std::string target = "-";       // SHARE: receiver, DENIED: what was tried, BLOCK: which user
    bool unauthorized = false;      // only used for SHARE
};

// One edge of the transfer graph: sender -> receiver, for one document, at one time.
struct Transfer
{
    std::string from;
    std::string to;
    std::string docId;
    long long time = 0;
    bool unauthorized = false;
};

struct Alert
{
    int id = 0;
    std::string type;               // "RISK" or "EXTERNAL"
    std::string userId;             // the suspicious user
    std::string docId = "-";
    int risk = 0;
    long long time = 0;
    std::string officerId = "-";    // officer the alert was given to (round robin)
    std::string status = "PENDING"; // PENDING -> PROCESSED -> RESOLVED
    std::string message;
};

// A user's risk score, used when sorting users by risk.
struct RiskEntry
{
    std::string userId;
    int score = 0;
};

// What an action returns so the menu can show a message.
struct ActionResult
{
    bool ok = false;
    std::string message;
};

// ---------------------------------------------------------------------------
// Helper functions (written in Models.cpp)
// ---------------------------------------------------------------------------

int levelToNumber(Level level);
Level numberToLevel(int number);
std::string levelName(Level level);
bool isSensitive(Level level);          // Confidential or Top Secret

std::string roleName(Role role);        // "Admin", "Security Officer", "Employee"
std::string roleCode(Role role);        // "ADMIN", "OFFICER", "EMPLOYEE" (used in files)
bool codeToRole(const std::string& code, Role& role);

#endif
