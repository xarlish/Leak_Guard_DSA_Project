// OfficerRing.cpp - Member 3 (M. Ismail Ahmed)

#include "OfficerRing.h"

OfficerRing::OfficerRing()
{
    last = nullptr;
    current = nullptr;
    size = 0;
}

OfficerRing::~OfficerRing()
{
    clear();
}

bool OfficerRing::isEmpty()
{
    return size == 0;
}

// Adds the officer at the end of the circle.
void OfficerRing::addOfficer(const std::string& officerId)
{
    CircularNode* node = new CircularNode;
    node->officerId = officerId;

    if (last == nullptr)
    {
        node->next = node;          // only one node: it points to itself
        last = node;
    }
    else
    {
        node->next = last->next;    // new node points to the first node
        last->next = node;          // old last node points to the new node
        last = node;                // the new node is now the last one
    }
    size++;
}

bool OfficerRing::removeOfficer(const std::string& officerId)
{
    if (last == nullptr)
    {
        return false;
    }

    // Walk around the circle once, looking at the node AFTER "previous".
    CircularNode* previous = last;
    for (int i = 0; i < size; i++)
    {
        CircularNode* node = previous->next;
        if (node->officerId == officerId)
        {
            if (size == 1)
            {
                last = nullptr;
                current = nullptr;
            }
            else
            {
                previous->next = node->next;   // skip over the node
                if (node == last)
                {
                    last = previous;
                }
                if (node == current)
                {
                    current = previous;        // so the next alert goes to node->next
                }
            }
            delete node;
            size--;
            return true;
        }
        previous = node;
    }
    return false;
}

std::string OfficerRing::nextOfficer()
{
    if (last == nullptr)
    {
        return "-";   // no officers
    }
    if (current == nullptr)
    {
        current = last->next;      // start with the first officer
    }
    else
    {
        current = current->next;   // move to the next officer in the circle
    }
    return current->officerId;
}

std::string OfficerRing::currentOfficer()
{
    if (current == nullptr)
    {
        return "";
    }
    return current->officerId;
}

void OfficerRing::setCurrent(const std::string& officerId)
{
    if (last == nullptr)
    {
        return;
    }
    CircularNode* node = last->next;
    for (int i = 0; i < size; i++)
    {
        if (node->officerId == officerId)
        {
            current = node;
            return;
        }
        node = node->next;
    }
}

std::vector<std::string> OfficerRing::allOfficers()
{
    std::vector<std::string> list;
    if (last == nullptr)
    {
        return list;
    }
    CircularNode* node = last->next;
    for (int i = 0; i < size; i++)
    {
        list.push_back(node->officerId);
        node = node->next;
    }
    return list;
}

void OfficerRing::clear()
{
    if (last != nullptr)
    {
        CircularNode* node = last->next;
        for (int i = 0; i < size; i++)
        {
            CircularNode* nextNode = node->next;
            delete node;
            node = nextNode;
        }
    }
    last = nullptr;
    current = nullptr;
    size = 0;
}
