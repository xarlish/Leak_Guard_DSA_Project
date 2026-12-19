// EmployeeActions.cpp - Member 2 (Zarlish Nazzad)

#include "EmployeeActions.h"

#include "../Member1/DocumentManager.h"
#include "../Member1/UserManager.h"
#include "../ismail/LeakInvestigator.h"
#include "../ismail/LeakMonitor.h"
#include "../ismail/LeakTracingGraph.h"
#include "../common/Utils.h"
#include "AccessControl.h"
#include "ActivityLog.h"

EmployeeActions::EmployeeActions(UserManager& usersRef, DocumentManager& docsRef,
                                 ActivityLog& logRef, LeakTracingGraph& graphRef,
                                 LeakMonitor& monitorRef, LeakInvestigator& investigatorRef)
    : users(usersRef),
      docs(docsRef),
      log(logRef),
      graph(graphRef),
      monitor(monitorRef),
      investigator(investigatorRef)
{
}

std::vector<Document*> EmployeeActions::listMyDocuments(const User& user)
{
    std::vector<Document*> result;
    std::vector<Document*> all = docs.allDocuments();
    for (int i = 0; i < (int)all.size(); i++)
    {
        if (AccessControl::checkAccess(user, *all[i]))
        {
            result.push_back(all[i]);
        }
    }
    return result;
}

std::vector<Document*> EmployeeActions::listReceivedAboveClearance(const User& user)
{
    std::vector<Document*> result;
    std::vector<std::string> received = graph.documentsReceivedBy(user.id);
    for (int i = 0; i < (int)received.size(); i++)
    {
        Document* doc = docs.searchDocument(received[i]);
        if (doc != nullptr && !AccessControl::checkAccess(user, *doc))
        {
            result.push_back(doc);
        }
    }
    return result;
}

ActionResult EmployeeActions::openDocument(const User& user, const std::string& docId,
                                           const std::string& action)
{
    ActionResult result;
    Document* doc = docs.searchDocument(docId);
    if (doc == nullptr)
    {
        result.ok = false;
        result.message = "No document with ID " + toUpperCase(docId) + ".";
        return result;
    }

    long long now = currentTime();

    // 1. Access check. If refused, record it and stop.
    if (!AccessControl::checkAccess(user, *doc))
    {
        AccessControl::denyAccess(log, user, *doc, action, now);
        monitor.checkUser(user.id, now);   // denied attempts raise the risk score
        result.ok = false;
        result.message = "ACCESS DENIED: " + doc->id + " is " + levelName(doc->level) +
                         " but your clearance is " + levelName(user.clearance) +
                         ". This attempt has been recorded.";
        return result;
    }

    // 2. Allowed: write it to the log.
    LogEntry entry;
    entry.time = now;
    entry.userId = user.id;
    entry.docId = doc->id;
    entry.action = action;
    entry.level = doc->level;
    log.logActivity(entry);

    // 3. Remember the time of sensitive accesses (for the "burst" check).
    if (isSensitive(doc->level))
    {
        monitor.recordAccessTime(user.id, now);
    }
    monitor.checkUser(user.id, now);

    std::string verb = "Opened";
    if (action == ACTION_COPY)
    {
        verb = "Copied";
    }
    if (action == ACTION_DOWNLOAD)
    {
        verb = "Downloaded";
    }
    result.ok = true;
    result.message = verb + " \"" + doc->title + "\" (" + levelName(doc->level) + ").";
    return result;
}

ActionResult EmployeeActions::viewDocument(const User& user, const std::string& docId)
{
    return openDocument(user, docId, ACTION_VIEW);
}

ActionResult EmployeeActions::copyDocument(const User& user, const std::string& docId)
{
    return openDocument(user, docId, ACTION_COPY);
}

ActionResult EmployeeActions::downloadDocument(const User& user, const std::string& docId)
{
    return openDocument(user, docId, ACTION_DOWNLOAD);
}

ActionResult EmployeeActions::shareDocument(const User& sender, const std::string& docId,
                                            const std::string& receiverText)
{
    ActionResult result;
    Document* doc = docs.searchDocument(docId);
    if (doc == nullptr)
    {
        result.ok = false;
        result.message = "No document with ID " + toUpperCase(docId) + ".";
        return result;
    }

    // Find the receiver (a user, or EXTERNAL).
    std::string receiverId = toUpperCase(trim(receiverText));
    bool toExternal = (receiverId == EXTERNAL_ID);
    User* receiver = nullptr;
    if (!toExternal)
    {
        receiver = users.findUser(receiverId);
        if (receiver == nullptr)
        {
            result.ok = false;
            result.message = "No user with ID " + receiverId + ".";
            return result;
        }
    }
    if (receiverId == sender.id)
    {
        result.ok = false;
        result.message = "You cannot share a document with yourself.";
        return result;
    }

    long long now = currentTime();

    // The sender must actually have the document: by clearance or by having received it.
    bool senderHasIt = false;
    if (AccessControl::checkAccess(sender, *doc))
    {
        senderHasIt = true;
    }
    if (graph.hasReceived(sender.id, doc->id))
    {
        senderHasIt = true;
    }
    if (!senderHasIt)
    {
        AccessControl::denyAccess(log, sender, *doc, ACTION_SHARE, now);
        monitor.checkUser(sender.id, now);
        result.ok = false;
        result.message = "ACCESS DENIED: you do not have document " + doc->id +
                         ". This attempt has been recorded.";
        return result;
    }

    // 1. Authorized or unauthorized?
    bool unauthorized = AccessControl::isUnauthorizedTransfer(receiver, *doc);

    // 2. Add the edge to the transfer graph.
    Transfer transfer;
    transfer.from = sender.id;
    transfer.to = receiverId;
    transfer.docId = doc->id;
    transfer.time = now;
    transfer.unauthorized = unauthorized;
    graph.addTransfer(transfer);

    // 3. Write it to the log.
    LogEntry entry;
    entry.time = now;
    entry.userId = sender.id;
    entry.docId = doc->id;
    entry.action = ACTION_SHARE;
    entry.level = doc->level;
    entry.target = receiverId;
    entry.unauthorized = unauthorized;
    log.logActivity(entry);

    // 4. Reaching EXTERNAL = leaked. Mark it and raise an alert.
    std::string documentId = doc->id;
    std::string documentTitle = doc->title;
    if (toExternal)
    {
        investigator.markLeaked(documentId, EXTERNAL_ID, SYSTEM_ID, now);
        int risk = monitor.calculateRisk(sender.id, now);
        std::string message = "Document " + documentId + " (" + documentTitle +
                              ") was sent outside the organization by " + sender.id + " (" +
                              sender.name + ")";
        monitor.raiseAlert("EXTERNAL", sender.id, documentId, risk, message, now);
    }

    // 5. Update the sender's risk score (may raise a RISK alert).
    monitor.checkUser(sender.id, now);

    result.ok = true;
    result.message = "Shared " + documentId + " with " + receiverId + ".";
    if (unauthorized)
    {
        result.message = result.message +
                         "\n  WARNING: this transfer is UNAUTHORIZED (the receiver is not cleared "
                         "for this document) and has been recorded.";
    }
    return result;
}
