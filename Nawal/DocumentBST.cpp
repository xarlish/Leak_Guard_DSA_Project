// DocumentBST.cpp - Member 1 (Nawal Aamer)

#include "DocumentBST.h"

DocumentBST::DocumentBST()
{
    root = nullptr;
    count = 0;
}

DocumentBST::~DocumentBST()
{
    clear();
}

void DocumentBST::clear()
{
    deleteAll(root);
    root = nullptr;
    count = 0;
}

// Deletes every node (post-order: children first, then the node itself).
void DocumentBST::deleteAll(BSTNode* node)
{
    if (node == nullptr)
    {
        return;
    }
    deleteAll(node->left);
    deleteAll(node->right);
    delete node;
}

// ---------------------------------------------------------------------------
// Insert
// ---------------------------------------------------------------------------

BSTNode* DocumentBST::insertNode(BSTNode* node, const Document& doc, bool& inserted)
{
    // Found an empty spot: create the new node here.
    if (node == nullptr)
    {
        BSTNode* newNode = new BSTNode;
        newNode->data = doc;
        newNode->left = nullptr;
        newNode->right = nullptr;
        inserted = true;
        return newNode;
    }

    if (doc.id < node->data.id)
    {
        node->left = insertNode(node->left, doc, inserted);    // go left
    }
    else if (doc.id > node->data.id)
    {
        node->right = insertNode(node->right, doc, inserted);  // go right
    }
    // If the IDs are equal it is a duplicate, so nothing is inserted.
    return node;
}

bool DocumentBST::insert(const Document& doc)
{
    bool inserted = false;
    root = insertNode(root, doc, inserted);
    if (inserted)
    {
        count++;
    }
    return inserted;
}

// ---------------------------------------------------------------------------
// Search
// ---------------------------------------------------------------------------

BSTNode* DocumentBST::searchNode(BSTNode* node, const std::string& id)
{
    if (node == nullptr)
    {
        return nullptr;  // not found
    }
    if (id == node->data.id)
    {
        return node;     // found
    }
    if (id < node->data.id)
    {
        return searchNode(node->left, id);
    }
    return searchNode(node->right, id);
}

Document* DocumentBST::search(const std::string& id)
{
    BSTNode* node = searchNode(root, id);
    if (node == nullptr)
    {
        return nullptr;
    }
    return &node->data;
}

// ---------------------------------------------------------------------------
// Remove
// ---------------------------------------------------------------------------

BSTNode* DocumentBST::smallestNode(BSTNode* node)
{
    while (node->left != nullptr)
    {
        node = node->left;
    }
    return node;
}

BSTNode* DocumentBST::removeNode(BSTNode* node, const std::string& id, bool& removed)
{
    if (node == nullptr)
    {
        return nullptr;  // ID not in the tree
    }

    if (id < node->data.id)
    {
        node->left = removeNode(node->left, id, removed);
        return node;
    }
    if (id > node->data.id)
    {
        node->right = removeNode(node->right, id, removed);
        return node;
    }

    // This is the node to remove.
    removed = true;

    // Case 1 and 2: no left child -> replace the node with its right child
    // (which may also be empty).
    if (node->left == nullptr)
    {
        BSTNode* rightChild = node->right;
        delete node;
        return rightChild;
    }
    // Case 2: no right child -> replace the node with its left child.
    if (node->right == nullptr)
    {
        BSTNode* leftChild = node->left;
        delete node;
        return leftChild;
    }

    // Case 3: two children.
    // Copy the smallest document of the right subtree (the "in-order successor")
    // into this node, then remove that successor from the right subtree.
    BSTNode* successor = smallestNode(node->right);
    std::string successorId = successor->data.id;
    node->data = successor->data;
    bool ignore = false;
    node->right = removeNode(node->right, successorId, ignore);
    return node;
}

bool DocumentBST::remove(const std::string& id)
{
    bool removed = false;
    root = removeNode(root, id, removed);
    if (removed)
    {
        count--;
    }
    return removed;
}

// ---------------------------------------------------------------------------
// Traversal, height, size
// ---------------------------------------------------------------------------

// In-order = left subtree, then the node, then right subtree -> sorted by ID.
void DocumentBST::inOrderVisit(BSTNode* node, std::vector<Document*>& list)
{
    if (node == nullptr)
    {
        return;
    }
    inOrderVisit(node->left, list);
    list.push_back(&node->data);
    inOrderVisit(node->right, list);
}

std::vector<Document*> DocumentBST::inOrder()
{
    std::vector<Document*> list;
    inOrderVisit(root, list);
    return list;
}

int DocumentBST::heightOf(BSTNode* node)
{
    if (node == nullptr)
    {
        return 0;
    }
    int leftHeight = heightOf(node->left);
    int rightHeight = heightOf(node->right);
    if (leftHeight > rightHeight)
    {
        return leftHeight + 1;
    }
    return rightHeight + 1;
}

int DocumentBST::height()
{
    return heightOf(root);
}

int DocumentBST::size()
{
    return count;
}
