// MergeSort.h - Member 1 (Nawal Aamer)
//
// Our own merge sort. It is used in two places:
//   1. Documents sorted by title or by security level (Feature 2)
//   2. Users sorted by risk score, highest first (Feature 6)
//
// How merge sort works:
//   - Split the list into two halves.
//   - Sort each half (by calling merge sort again = recursion).
//   - Merge the two sorted halves into one sorted list.
//
// Time:  O(n log n) always.   Extra memory: O(n) for the temporary list.

#ifndef MERGE_SORT_H
#define MERGE_SORT_H

#include <vector>

#include "../common/Models.h"

enum class DocSortKey
{
    Title,
    Level
};

// Sorts documents by title (A to Z) or by level (Top Secret first).
void mergeSortDocuments(std::vector<Document*>& docs, DocSortKey key);

// Sorts users by risk score, highest score first.
void mergeSortRisk(std::vector<RiskEntry>& list);

#endif
