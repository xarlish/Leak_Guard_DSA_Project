// Our own insertion sort and bubble sort. They are slow on big lists (O(n^2))
// so we only use them on SMALL lists:
//   insertion sort -> one user's log entries, grouped by document ID (Feature 5)
//   bubble sort    -> department names in the report (Feature 8)
//
// Both: worst/average O(n^2), best O(n) when the list is already sorted.

#ifndef SIMPLE_SORTS_H
#define SIMPLE_SORTS_H

#include <string>
#include <vector>

#include "../common/Models.h"

// Sorts log entries by document ID. Entries with the same document ID keep
// their time order (insertion sort is "stable").
void insertionSortByDocument(std::vector<LogEntry>& entries);

// Sorts names from A to Z (ignoring capital letters).
void bubbleSortNames(std::vector<std::string>& names);

#endif
