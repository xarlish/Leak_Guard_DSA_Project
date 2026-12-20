// DocumentBST.h - Member 1 (Nawal Aamer)
//
// Our own Binary Search Tree (BST) of documents, ordered by document ID.
// Rule: everything in a node's LEFT subtree has a smaller ID, everything in
// its RIGHT subtree has a bigger ID.
//
//   insert / search / remove : O(log n) on average.
//                              O(n) in the worst case: if IDs are inserted in
//                              sorted order (D01, D02, D03...) the tree becomes
//                              one long chain. That is why DocumentManager
//                              shuffles the documents before loading them.
//   in-order traversal       : O(n), visits the documents sorted by ID.
//
// insert, search, remove, traversal and height all use recursion.

#ifndef DOCUMENT_BST_H
#define DOCUMENT_BST_H

#include <string>
#include <vector>

#include "../common/Models.h"

struct BSTNode
{
    Document data;
    BSTNode* left;
    BSTNode* right;
};

class DocumentBST
{
public:
    DocumentBST();
    ~DocumentBST();

    bool insert(const Document& doc);            // false if the ID already exists
    Document* search(const std::string& id);     // nullptr if not found
    bool remove(const std::string& id);          // handles 0, 1 and 2 children

    std::vector<Document*> inOrder();            // all documents, sorted by ID
    int height();
    int size();
    void clear();

private:
    BSTNode* root;
    int count;

    BSTNode* insertNode(BSTNode* node, const Document& doc, bool& inserted);
    BSTNode* searchNode(BSTNode* node, const std::string& id);
    BSTNode* removeNode(BSTNode* node, const std::string& id, bool& removed);
    BSTNode* smallestNode(BSTNode* node);
    void inOrderVisit(BSTNode* node, std::vector<Document*>& list);
    int heightOf(BSTNode* node);
    void deleteAll(BSTNode* node);
};

#endif
