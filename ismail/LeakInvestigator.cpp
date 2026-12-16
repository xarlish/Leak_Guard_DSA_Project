// LeakInvestigator.cpp - Member 3 (M. Ismail Ahmed)

#include "LeakInvestigator.h"

#include <fstream>
#include <iostream>

#include "../Member1/DocumentManager.h"
#include "../Member1/UserManager.h"
#include "../Member2/ActivityLog.h"
#include "../common/Utils.h"
#include "LeakTracingGraph.h"

LeakInvestigator::LeakInvestigator(DocumentManager& docsRef, UserManager& usersRef,
                                   LeakTracingGraph& graphRef, ActivityLog& logRef)
    : docs(docsRef), users(usersRef), graph(graphRef), log(logRef)
{
}

ActionResult LeakInvestigator::markLeaked(const std::string& docId, const std::string& holderText,
                                          const std::string& byUserId, long long time)
{
    ActionResult result;
    Document* doc = docs.searchDocument(docId);
    if (doc == nullptr)
    {
        result.ok = false;
        result.message = "No document with ID " + toUpperCase(docId) + ".";
        return result;
    }

    std::string holderId = toUpperCase(trim(holderText));
    if (holderId != EXTERNAL_ID && users.findUser(holderId) == nullptr)
    {
        result.ok = false;
        result.message = "Holder must be a user ID or EXTERNAL.";
        return result;
    }

    doc->leaked = true;
    doc->foundHolder = holderId;
    doc->leakedAt = time;

    LogEntry entry;
    entry.time = time;
    entry.userId = byUserId;
    entry.docId = doc->id;
    entry.action = ACTION_MARK_LEAKED;
    entry.level = doc->level;
    entry.target = "found with " + holderId;
    log.logActivity(entry);

    result.ok = true;
    result.message = "Document " + doc->id + " marked as LEAKED (found with " + holderId + ").";
    return result;
}

Investigation LeakInvestigator::investigate(const std::string& docId)
{
    Investigation result;
    result.time = currentTime();

    Document* doc = docs.searchDocument(docId);
    if (doc == nullptr)
    {
        result.message = "No document with ID " + toUpperCase(docId) + ".";
        return result;
    }
    if (!doc->leaked)
    {
        result.message = "Document " + doc->id + " is not marked as leaked. Mark it first.";
        return result;
    }

    result.ok = true;
    result.docId = doc->id;
    result.title = doc->title;
    result.ownerId = doc->ownerId;
    result.holderId = doc->foundHolder;
    result.startUser = doc->ownerId;

    // Step 1: BFS from the owner to the holder.
    std::vector<std::string> startUsers;
    startUsers.push_back(doc->ownerId);
    result.path = graph.tracePath(doc->id, startUsers, result.holderId);

    // Step 2: no path from the owner? Start from everyone who was cleared for it.
    if (result.path.empty() && result.holderId != doc->ownerId)
    {
        std::vector<std::string> clearedUsers;
        std::vector<User*> all = users.allUsers();
        for (int i = 0; i < (int)all.size(); i++)
        {
            if (all[i]->clearance >= doc->level && all[i]->id != result.holderId)
            {
                clearedUsers.push_back(all[i]->id);
            }
        }
        result.path = graph.tracePath(doc->id, clearedUsers, result.holderId);
        if (!result.path.empty())
        {
            result.startUser = result.path[0].from;
            result.note = "No transfer chain starts at the owner. The chain starts at " +
                          result.startUser + ", who was cleared for this document.";
        }
    }

    // Step 3: everyone who received the document (DFS).
    result.receivers = graph.findReceivers(doc->id, result.startUser);

    // Step 4: the leak source.
    result.sourceId = graph.findSource(result.path);
    if (result.sourceId == "")
    {
        if (result.path.empty())
        {
            if (result.holderId == EXTERNAL_ID)
            {
                result.sourceId = "UNKNOWN";
                result.note = "No recorded transfers reach EXTERNAL.";
            }
            else
            {
                result.sourceId = result.holderId;
                result.note = "No recorded transfers reach the holder, so the holder is the "
                              "only suspect.";
            }
        }
        else
        {
            // Every transfer was authorized: the holder leaked it outside the system.
            result.sourceId = result.holderId;
            result.note = "Every transfer on the path was authorized, so the holder is the "
                          "most likely source.";
        }
    }
    return result;
}

void LeakInvestigator::printInvestigation(const Investigation& result)
{
    if (!result.ok)
    {
        std::cout << "  " << result.message << "\n";
        return;
    }
    std::cout << "\n  ===== LEAK INVESTIGATION: " << result.docId << " (" << result.title
              << ") =====\n";
    std::cout << "  Owner:        " << result.ownerId << "\n";
    std::cout << "  Found with:   " << result.holderId << "\n";

    std::cout << "\n  Path of the document (BFS, in time order):\n";
    if (result.path.empty())
    {
        std::cout << "    (no path found)\n";
    }
    else
    {
        graph.printPath(result.path);
    }

    std::cout << "\n  Everyone who received it (DFS from " << result.startUser << "): ";
    if (result.receivers.empty())
    {
        std::cout << "(nobody)";
    }
    for (int i = 0; i < (int)result.receivers.size(); i++)
    {
        if (i > 0)
        {
            std::cout << ", ";
        }
        std::cout << result.receivers[i];
    }
    std::cout << "\n";

    std::cout << "\n  >>> LEAK SOURCE: " << result.sourceId;
    User* source = users.findUser(result.sourceId);
    if (source != nullptr)
    {
        std::cout << " (" << source->name << ", " << source->department << ")";
    }
    std::cout << "\n";
    if (result.note != "")
    {
        std::cout << "  Note: " << result.note << "\n";
    }
}

// Appends one line: time|doc|holder|source|path|receivers
bool LeakInvestigator::saveInvestigation(const Investigation& result, const std::string& fileName)
{
    if (!result.ok)
    {
        return false;
    }
    std::ofstream file(fileName, std::ios::app);   // app = add to the end of the file
    if (!file)
    {
        return false;
    }

    std::string pathText = result.startUser;
    for (int i = 0; i < (int)result.path.size(); i++)
    {
        pathText = pathText + " -> " + result.path[i].to;
    }
    if (result.path.empty())
    {
        pathText = "(no path)";
    }

    std::string receiversText = "";
    for (int i = 0; i < (int)result.receivers.size(); i++)
    {
        if (i > 0)
        {
            receiversText = receiversText + ",";
        }
        receiversText = receiversText + result.receivers[i];
    }
    if (receiversText == "")
    {
        receiversText = "-";
    }

    file << result.time << "|" << result.docId << "|" << result.holderId << "|" << result.sourceId
         << "|" << pathText << "|" << receiversText << "\n";
    return true;
}
