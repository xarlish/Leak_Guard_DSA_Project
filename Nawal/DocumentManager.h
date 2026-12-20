// DocumentManager.h - Member 1 (Nawal Aamer)
// Feature 2: Document Management and Classification.
//
// Data structures used:
//   DocumentBST               our own BST, documents by ID
//   std::vector<TitleEntry>   array kept sorted by title, searched with our
//                             own binary search
//   mergeSortDocuments        to display documents sorted by title or level

#ifndef DOCUMENT_MANAGER_H
#define DOCUMENT_MANAGER_H

#include <string>
#include <vector>

#include "../common/Models.h"
#include "DocumentBST.h"
#include "MergeSort.h"

// One entry of the title-sorted array.
struct TitleEntry
{
    std::string title;  // title in lower case (so the search ignores capitals)
    std::string id;
};

class DocumentManager
{
public:
    // Adds to the BST (O(log n)) and to the sorted title array (O(n)).
    bool addDocument(Document doc, std::string& error);

    // Search by ID using the BST. O(log n) average.
    Document* searchDocument(const std::string& id);

    // Binary search on the title array. Finds titles that START with the
    // given text (an exact title also works). O(log n) + number of matches.
    std::vector<Document*> searchByTitle(const std::string& text);

    // Removes from the BST and from the title array.
    bool deleteDocument(const std::string& id);

    // All documents sorted by title or by security level (merge sort).
    std::vector<Document*> sortDocuments(DocSortKey key);

    // Prints a table of documents.
    void displayDocuments(const std::vector<Document*>& docs);

    std::vector<Document*> allDocuments();   // sorted by ID (BST in-order)
    std::string nextDocumentId();            // next free ID: D21, D22, ...
    int count();
    int treeHeight();

    bool saveDocuments(const std::string& fileName);
    bool loadDocuments(const std::string& fileName);   // inserts in shuffled order
    void clear();

private:
    DocumentBST tree;
    std::vector<TitleEntry> titles;   // always kept sorted by (title, id)

    // Own binary search: position of the first entry that is not smaller than (title, id).
    int findPosition(const std::string& title, const std::string& id);
};

#endif
