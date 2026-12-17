// LeakTracingGraph.h - Member 3 (M. Ismail Ahmed)
// Feature 7: Leak Source Tracing.
//
// A DIRECTED graph of document transfers.
//   Nodes: users, plus the special node EXTERNAL.
//   Edges: one per share, sender -> receiver, labelled with document ID and time.
//
// Stored as ADJACENCY LISTS: a hash map from user ID to a linked list
// (std::list) of the transfers that user sent.
// We also keep every transfer in an array in the order it happened, which is
// used for saving to the file and for simple lookups.
//
//   tracePath     : BFS (breadth-first search), O(V + E)
//   findReceivers : recursive DFS (depth-first search), O(V + E)

#ifndef LEAK_TRACING_GRAPH_H
#define LEAK_TRACING_GRAPH_H

#include <list>
#include <string>
#include <unordered_map>
#include <vector>

#include "../common/Models.h"

class LeakTracingGraph
{
public:
    void addTransfer(const Transfer& transfer);

    // Did this user receive this document from anyone?
    bool hasReceived(const std::string& userId, const std::string& docId);
    std::vector<std::string> documentsReceivedBy(const std::string& userId);

    // BFS: finds the time-ordered chain of transfers of one document from one of
    // the start users to the holder. Each next transfer must happen AFTER the
    // sender got the document. Returns the transfers in order (start -> holder),
    // or an empty list if there is no such chain.
    std::vector<Transfer> tracePath(const std::string& docId,
                                    const std::vector<std::string>& startUsers,
                                    const std::string& holderId);

    // Recursive DFS: everyone who received the document, starting from startUser.
    std::vector<std::string> findReceivers(const std::string& docId, const std::string& startUser);

    // The leak source = sender of the FIRST unauthorized transfer on the path.
    // Returns "" if every transfer on the path is authorized.
    std::string findSource(const std::vector<Transfer>& path);

    void printPath(const std::vector<Transfer>& path);

    // Removes a user and every transfer to or from him/her. O(V + E).
    void removeUser(const std::string& userId);

    std::vector<Transfer> allTransfers();
    std::vector<Transfer> transfersOfDocument(const std::string& docId);
    int transferCount();

    bool saveTransfers(const std::string& fileName);
    bool loadTransfers(const std::string& fileName);
    void clear();

private:
    // Adjacency lists: sender ID -> linked list of transfers he/she sent.
    std::unordered_map<std::string, std::list<Transfer>> adjacency;
    // Every transfer, in the order it happened.
    std::vector<Transfer> transferList;

    void dfsVisit(const std::string& docId, const std::string& user,
                  std::unordered_map<std::string, bool>& visited,
                  std::vector<std::string>& receivers);
};

#endif
