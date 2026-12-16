// LeakInvestigator.h - Member 3 (M. Ismail Ahmed)
// Feature 7: Leak Source Tracing (marking, investigating, saving).
//
// Steps of an investigation:
//   1. The document must be marked as leaked, with the person found holding it.
//   2. BFS finds the time-ordered path from the owner to the holder.
//      (If no path starts at the owner, the chain began with someone else who
//       was cleared for the document, so we search again from those people.)
//   3. The path is rebuilt with a stack and printed from owner to holder.
//   4. Recursive DFS lists everyone who received the document.
//   5. The leak source = sender of the FIRST unauthorized transfer on the path.
//   6. The result is appended to the investigations file.

#ifndef LEAK_INVESTIGATOR_H
#define LEAK_INVESTIGATOR_H

#include <string>
#include <vector>

#include "../common/Models.h"

class DocumentManager;
class UserManager;
class LeakTracingGraph;
class ActivityLog;

struct Investigation
{
    bool ok = false;
    std::string message;          // error message when ok is false
    std::string docId;
    std::string title;
    std::string ownerId;
    std::string holderId;
    std::string startUser;        // first person on the path (normally the owner)
    std::string sourceId;         // the leak source
    std::vector<Transfer> path;
    std::vector<std::string> receivers;
    std::string note;
    long long time = 0;
};

class LeakInvestigator
{
public:
    LeakInvestigator(DocumentManager& docs, UserManager& users, LeakTracingGraph& graph,
                     ActivityLog& log);

    // holderId is a user ID or EXTERNAL. byUserId is the officer (or SYSTEM).
    ActionResult markLeaked(const std::string& docId, const std::string& holderId,
                            const std::string& byUserId, long long time);

    Investigation investigate(const std::string& docId);
    void printInvestigation(const Investigation& result);
    bool saveInvestigation(const Investigation& result, const std::string& fileName);

private:
    DocumentManager& docs;
    UserManager& users;
    LeakTracingGraph& graph;
    ActivityLog& log;
};

#endif
