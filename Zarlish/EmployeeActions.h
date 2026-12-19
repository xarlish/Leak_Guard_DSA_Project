// EmployeeActions.h - Member 2 (Zarlish Nazzad)
// Feature 4: Employee Document Actions.
//
// View / copy / download: allowed only after the access check. A refused
// attempt is written to the log as DENIED (and raises the user's risk score).
//
// Share: the system does NOT stop a share to someone with low clearance or to
// EXTERNAL - that is exactly the leak we want to catch. Instead, every share:
//   1. is marked authorized or unauthorized,
//   2. is added as an edge to the transfer graph,
//   3. is written to the activity log.
// A share to EXTERNAL automatically marks the document as leaked and raises an alert.
//
// A user can share a document if his/her clearance allows it, OR if he/she
// already received a copy from someone (this is how a leak travels).

#ifndef EMPLOYEE_ACTIONS_H
#define EMPLOYEE_ACTIONS_H

#include <string>
#include <vector>

#include "../common/Models.h"

class UserManager;
class DocumentManager;
class ActivityLog;
class LeakTracingGraph;
class LeakMonitor;
class LeakInvestigator;

class EmployeeActions
{
public:
    EmployeeActions(UserManager& users, DocumentManager& docs, ActivityLog& log,
                    LeakTracingGraph& graph, LeakMonitor& monitor, LeakInvestigator& investigator);

    // Documents the user's clearance allows.
    std::vector<Document*> listMyDocuments(const User& user);
    // Documents the user received from someone even though his/her clearance is too low.
    std::vector<Document*> listReceivedAboveClearance(const User& user);

    ActionResult viewDocument(const User& user, const std::string& docId);
    ActionResult copyDocument(const User& user, const std::string& docId);
    ActionResult downloadDocument(const User& user, const std::string& docId);

    // receiverId can be a user ID or EXTERNAL.
    ActionResult shareDocument(const User& sender, const std::string& docId,
                               const std::string& receiverId);

private:
    UserManager& users;
    DocumentManager& docs;
    ActivityLog& log;
    LeakTracingGraph& graph;
    LeakMonitor& monitor;
    LeakInvestigator& investigator;

    // Shared code for view, copy and download.
    ActionResult openDocument(const User& user, const std::string& docId,
                              const std::string& action);
};

#endif
