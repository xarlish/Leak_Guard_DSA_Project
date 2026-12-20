// MergeSort.cpp - Member 1 (Nawal Aamer)

#include "MergeSort.h"

#include "../common/Utils.h"

// ===========================================================================
// Merge sort for documents
// ===========================================================================

// Returns true if document a should come before document b.
static bool documentComesFirst(Document* a, Document* b, DocSortKey key)
{
    if (key == DocSortKey::Title)
    {
        std::string titleA = toLowerCase(a->title);
        std::string titleB = toLowerCase(b->title);
        if (titleA != titleB)
        {
            return titleA < titleB;
        }
        return a->id < b->id;
    }

    // Sort by level: higher level first, then by title.
    if (a->level != b->level)
    {
        return a->level > b->level;
    }
    return toLowerCase(a->title) < toLowerCase(b->title);
}

// Merges the two sorted parts docs[left..middle] and docs[middle+1..right].
static void mergeDocuments(std::vector<Document*>& docs, int left, int middle, int right,
                           DocSortKey key)
{
    std::vector<Document*> merged;
    int i = left;        // walks through the left part
    int j = middle + 1;  // walks through the right part

    // Take the smaller front element each time.
    while (i <= middle && j <= right)
    {
        if (documentComesFirst(docs[j], docs[i], key))
        {
            merged.push_back(docs[j]);
            j++;
        }
        else
        {
            merged.push_back(docs[i]);
            i++;
        }
    }

    // Copy whatever is left in either part.
    while (i <= middle)
    {
        merged.push_back(docs[i]);
        i++;
    }
    while (j <= right)
    {
        merged.push_back(docs[j]);
        j++;
    }

    // Put the merged result back into the original list.
    for (int k = 0; k < (int)merged.size(); k++)
    {
        docs[left + k] = merged[k];
    }
}

static void mergeSortDocumentsPart(std::vector<Document*>& docs, int left, int right,
                                   DocSortKey key)
{
    if (left >= right)
    {
        return;  // 0 or 1 element is already sorted
    }
    int middle = (left + right) / 2;
    mergeSortDocumentsPart(docs, left, middle, key);       // sort left half
    mergeSortDocumentsPart(docs, middle + 1, right, key);  // sort right half
    mergeDocuments(docs, left, middle, right, key);        // merge both halves
}

void mergeSortDocuments(std::vector<Document*>& docs, DocSortKey key)
{
    mergeSortDocumentsPart(docs, 0, (int)docs.size() - 1, key);
}

// ===========================================================================
// Merge sort for risk scores (highest first)
// ===========================================================================

// Returns true if entry a should come before entry b.
static bool riskComesFirst(const RiskEntry& a, const RiskEntry& b)
{
    if (a.score != b.score)
    {
        return a.score > b.score;
    }
    return a.userId < b.userId;
}

static void mergeRisk(std::vector<RiskEntry>& list, int left, int middle, int right)
{
    std::vector<RiskEntry> merged;
    int i = left;
    int j = middle + 1;

    while (i <= middle && j <= right)
    {
        if (riskComesFirst(list[j], list[i]))
        {
            merged.push_back(list[j]);
            j++;
        }
        else
        {
            merged.push_back(list[i]);
            i++;
        }
    }
    while (i <= middle)
    {
        merged.push_back(list[i]);
        i++;
    }
    while (j <= right)
    {
        merged.push_back(list[j]);
        j++;
    }

    for (int k = 0; k < (int)merged.size(); k++)
    {
        list[left + k] = merged[k];
    }
}

static void mergeSortRiskPart(std::vector<RiskEntry>& list, int left, int right)
{
    if (left >= right)
    {
        return;
    }
    int middle = (left + right) / 2;
    mergeSortRiskPart(list, left, middle);
    mergeSortRiskPart(list, middle + 1, right);
    mergeRisk(list, left, middle, right);
}

void mergeSortRisk(std::vector<RiskEntry>& list)
{
    mergeSortRiskPart(list, 0, (int)list.size() - 1);
}
