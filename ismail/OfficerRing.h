// OfficerRing.h - Member 3 (M. Ismail Ahmed)
//
// Our own CIRCULAR singly linked list of Security Officers.
// The last node points back to the first one, so going "next" forever visits
// the officers in turn: S01 -> S02 -> S03 -> S01 -> ...
// Used to give each new alert to the next officer (round robin).
//
//   nextOfficer: O(1)      add: O(1)      remove: O(n)

#ifndef OFFICER_RING_H
#define OFFICER_RING_H

#include <string>
#include <vector>

struct CircularNode
{
    std::string officerId;
    CircularNode* next;
};

class OfficerRing
{
public:
    OfficerRing();
    ~OfficerRing();

    void addOfficer(const std::string& officerId);
    bool removeOfficer(const std::string& officerId);
    std::string nextOfficer();        // moves to the next officer and returns his/her ID
    std::string currentOfficer();     // officer who got the last alert ("" if none)
    void setCurrent(const std::string& officerId);
    bool isEmpty();
    std::vector<std::string> allOfficers();
    void clear();

private:
    CircularNode* last;      // last node; last->next is the first node
    CircularNode* current;   // officer who received the latest alert
    int size;
};

#endif
