// LeakTracingGraph.cpp - Member 3 (M. Ismail Ahmed)

#include "LeakTracingGraph.h"

#include <fstream>
#include <iostream>
#include <queue>
#include <stack>

#include "../common/Utils.h"

void LeakTracingGraph::addTransfer(const Transfer& transfer)
{
    adjacency[transfer.from].push_back(transfer);   // edge in the sender's list
    transferList.push_back(transfer);
}

bool LeakTracingGraph::hasReceived(const std::string& userId, const std::string& docId)
{
    for (int i = 0; i < (int)transferList.size(); i++)
    {
        if (transferList[i].to == userId && transferList[i].docId == docId)
        {
            return true;
        }
    }
    return false;
}

std::vector<std::string> LeakTracingGraph::documentsReceivedBy(const std::string& userId)
{
    std::vector<std::string> docs;
    for (int i = 0; i < (int)transferList.size(); i++)
    {
        if (transferList[i].to != userId)
        {
            continue;
        }
        // Add the document only once.
        bool alreadyAdded = false;
        for (int j = 0; j < (int)docs.size(); j++)
        {
            if (docs[j] == transferList[i].docId)
            {
                alreadyAdded = true;
            }
        }
        if (!alreadyAdded)
        {
            docs.push_back(transferList[i].docId);
        }
    }
    return docs;
}

// ---------------------------------------------------------------------------
// BFS: trace the path of a leaked document
// ---------------------------------------------------------------------------
std::vector<Transfer> LeakTracingGraph::tracePath(const std::string& docId,
                                                  const std::vector<std::string>& startUsers,
                                                  const std::string& holderId)
{
    std::vector<Transfer> path;

    // gotItAt[user]   = the earliest time this user had the document
    // cameFrom[user]  = the transfer that gave the document to this user (parent link)
    std::unordered_map<std::string, long long> gotItAt;
    std::unordered_map<std::string, Transfer> cameFrom;

    // BFS frontier: a queue built on a linked list.
    std::queue<std::string, std::list<std::string>> frontier;

    // The start users had the document from the beginning (time -1).
    for (int i = 0; i < (int)startUsers.size(); i++)
    {
        if (startUsers[i] == holderId)
        {
            return path;   // the holder is a start user: there is no chain to trace
        }
        gotItAt[startUsers[i]] = -1;
        frontier.push(startUsers[i]);
    }

    bool found = false;
    while (!frontier.empty() && !found)
    {
        std::string user = frontier.front();
        frontier.pop();

        if (adjacency.count(user) == 0)
        {
            continue;   // this user never sent anything
        }

        std::list<Transfer>& edges = adjacency[user];
        std::list<Transfer>::iterator it;
        for (it = edges.begin(); it != edges.end(); it++)
        {
            Transfer edge = *it;

            // Only follow transfers of THIS document...
            if (edge.docId != docId)
            {
                continue;
            }
            // ...that happened AFTER the sender had the document.
            if (edge.time < gotItAt[user])
            {
                continue;
            }

            // Visit the receiver if it is new, or if it is now reached earlier.
            std::string receiver = edge.to;
            bool reachedEarlier = false;
            if (gotItAt.count(receiver) == 0)
            {
                reachedEarlier = true;
            }
            else if (edge.time < gotItAt[receiver])
            {
                reachedEarlier = true;
            }
            if (!reachedEarlier)
            {
                continue;
            }

            gotItAt[receiver] = edge.time;
            cameFrom[receiver] = edge;

            if (receiver == holderId)
            {
                found = true;
                break;
            }
            frontier.push(receiver);
        }
    }

    if (!found)
    {
        return path;   // empty: no chain reaches the holder
    }

    // Follow the parent links backwards (holder -> ... -> start user),
    // pushing each transfer onto a stack (built on a linked list).
    std::stack<Transfer, std::list<Transfer>> backwards;
    std::string current = holderId;
    while (cameFrom.count(current) > 0)
    {
        Transfer edge = cameFrom[current];
        backwards.push(edge);
        current = edge.from;
    }

    // Popping the stack gives the transfers in the right order (start -> holder).
    while (!backwards.empty())
    {
        path.push_back(backwards.top());
        backwards.pop();
    }
    return path;
}

// ---------------------------------------------------------------------------
// DFS: everyone who received the document
// ---------------------------------------------------------------------------
void LeakTracingGraph::dfsVisit(const std::string& docId, const std::string& user,
                                std::unordered_map<std::string, bool>& visited,
                                std::vector<std::string>& receivers)
{
    visited[user] = true;
    if (adjacency.count(user) == 0)
    {
        return;
    }
    std::list<Transfer>& edges = adjacency[user];
    std::list<Transfer>::iterator it;
    for (it = edges.begin(); it != edges.end(); it++)
    {
        if (it->docId == docId && visited.count(it->to) == 0)
        {
            receivers.push_back(it->to);
            dfsVisit(docId, it->to, visited, receivers);   // go deeper first (recursion)
        }
    }
}

std::vector<std::string> LeakTracingGraph::findReceivers(const std::string& docId,
                                                         const std::string& startUser)
{
    std::vector<std::string> receivers;
    std::unordered_map<std::string, bool> visited;
    dfsVisit(docId, startUser, visited, receivers);
    return receivers;
}

std::string LeakTracingGraph::findSource(const std::vector<Transfer>& path)
{
    for (int i = 0; i < (int)path.size(); i++)
    {
        if (path[i].unauthorized)
        {
            return path[i].from;
        }
    }
    return "";
}

void LeakTracingGraph::printPath(const std::vector<Transfer>& path)
{
    for (int i = 0; i < (int)path.size(); i++)
    {
        std::string label = "authorized";
        if (path[i].unauthorized)
        {
            label = "UNAUTHORIZED";
        }
        std::cout << "    " << (i + 1) << ". " << padRight(path[i].from, 4) << " -> "
                  << padRight(path[i].to, 9) << formatTime(path[i].time) << "   " << label << "\n";
    }
}

// ---------------------------------------------------------------------------
// Removing a user
// ---------------------------------------------------------------------------
void LeakTracingGraph::removeUser(const std::string& userId)
{
    // 1. Remove the user's own list of sent transfers.
    adjacency.erase(userId);

    // 2. Remove transfers sent TO the user from everybody else's list.
    std::unordered_map<std::string, std::list<Transfer>>::iterator mapIt;
    for (mapIt = adjacency.begin(); mapIt != adjacency.end(); mapIt++)
    {
        std::list<Transfer>& edges = mapIt->second;
        std::list<Transfer>::iterator it = edges.begin();
        while (it != edges.end())
        {
            if (it->to == userId)
            {
                it = edges.erase(it);   // erase returns the next position
            }
            else
            {
                it++;
            }
        }
    }

    // 3. Rebuild the array without this user's transfers.
    std::vector<Transfer> kept;
    for (int i = 0; i < (int)transferList.size(); i++)
    {
        if (transferList[i].from != userId && transferList[i].to != userId)
        {
            kept.push_back(transferList[i]);
        }
    }
    transferList = kept;
}

// ---------------------------------------------------------------------------
// Lists and files
// ---------------------------------------------------------------------------
std::vector<Transfer> LeakTracingGraph::allTransfers()
{
    return transferList;
}

std::vector<Transfer> LeakTracingGraph::transfersOfDocument(const std::string& docId)
{
    std::vector<Transfer> result;
    for (int i = 0; i < (int)transferList.size(); i++)
    {
        if (transferList[i].docId == docId)
        {
            result.push_back(transferList[i]);
        }
    }
    return result;
}

int LeakTracingGraph::transferCount()
{
    return (int)transferList.size();
}

// File format, one transfer per line: from|to|doc|time|unauthorized
bool LeakTracingGraph::saveTransfers(const std::string& fileName)
{
    std::ofstream file(fileName);
    if (!file)
    {
        return false;
    }
    for (int i = 0; i < (int)transferList.size(); i++)
    {
        Transfer t = transferList[i];
        int unauthorized = 0;
        if (t.unauthorized)
        {
            unauthorized = 1;
        }
        file << t.from << "|" << t.to << "|" << t.docId << "|" << t.time << "|" << unauthorized
             << "\n";
    }
    return true;
}

bool LeakTracingGraph::loadTransfers(const std::string& fileName)
{
    std::ifstream file(fileName);
    if (!file)
    {
        return false;
    }
    clear();
    std::string line;
    while (std::getline(file, line))
    {
        if (trim(line).empty() || line[0] == '#')
        {
            continue;
        }
        std::vector<std::string> parts = splitLine(line, '|');
        if (parts.size() < 5)
        {
            continue;
        }
        Transfer t;
        t.from = parts[0];
        t.to = parts[1];
        t.docId = parts[2];
        t.time = toLongLong(parts[3]);
        t.unauthorized = (parts[4] == "1");
        addTransfer(t);
    }
    return true;
}

void LeakTracingGraph::clear()
{
    adjacency.clear();
    transferList.clear();
}
