#include "SimpleSorts.h"

#include "../common/Utils.h"

// Insertion sort:
// Take the entries one by one and slide each one left until the entry before
// it has a smaller (or equal) document ID.
void insertionSortByDocument(std::vector<LogEntry>& entries)
{
    for (int i = 1; i < (int)entries.size(); i++)
    {
        LogEntry current = entries[i];
        int j = i - 1;

        // Move bigger entries one place to the right.
        while (j >= 0 && entries[j].docId > current.docId)
        {
            entries[j + 1] = entries[j];
            j--;
        }
        entries[j + 1] = current;
    }
}

// Bubble sort:
// Compare neighbours and swap them if they are in the wrong order.
// After each pass the biggest remaining name has "bubbled" to the end.
// If a whole pass makes no swap, the list is sorted and we stop early.
void bubbleSortNames(std::vector<std::string>& names)
{
    int n = (int)names.size();
    for (int pass = 0; pass < n - 1; pass++)
    {
        bool swapped = false;
        for (int j = 0; j < n - 1 - pass; j++)
        {
            if (toLowerCase(names[j]) > toLowerCase(names[j + 1]))
            {
                std::string temp = names[j];
                names[j] = names[j + 1];
                names[j + 1] = temp;
                swapped = true;
            }
        }
        if (!swapped)
        {
            break;
        }
    }
}
