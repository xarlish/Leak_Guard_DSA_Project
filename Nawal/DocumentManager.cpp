// DocumentManager.cpp - Member 1 (Nawal Aamer)

#include "DocumentManager.h"

#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>

#include "../common/Utils.h"

// ---------------------------------------------------------------------------
// Binary search
// ---------------------------------------------------------------------------

// Returns the first position whose entry is NOT smaller than (title, id).
// Each step looks at the middle and throws away half of the range: O(log n).
int DocumentManager::findPosition(const std::string& title, const std::string& id)
{
    int low = 0;
    int high = (int)titles.size();   // the answer is somewhere in [low, high]

    while (low < high)
    {
        int middle = (low + high) / 2;

        bool middleIsSmaller = false;
        if (titles[middle].title < title)
        {
            middleIsSmaller = true;
        }
        else if (titles[middle].title == title && titles[middle].id < id)
        {
            middleIsSmaller = true;
        }

        if (middleIsSmaller)
        {
            low = middle + 1;   // answer is in the right half
        }
        else
        {
            high = middle;      // answer is in the left half (or is middle)
        }
    }
    return low;
}

// ---------------------------------------------------------------------------
// Add, search, delete
// ---------------------------------------------------------------------------

bool DocumentManager::addDocument(Document doc, std::string& error)
{
    doc.id = toUpperCase(trim(doc.id));
    doc.title = removeBars(doc.title);
    doc.ownerId = toUpperCase(trim(doc.ownerId));

    if (doc.id.empty() || doc.id == "-" || doc.id.find('|') != std::string::npos)
    {
        error = "Invalid document ID.";
        return false;
    }
    if (doc.title.empty())
    {
        error = "Title cannot be empty.";
        return false;
    }
    if (!tree.insert(doc))
    {
        error = "Document ID " + doc.id + " already exists.";
        return false;
    }

    // Insert into the title array at the right place so it stays sorted.
    TitleEntry entry;
    entry.title = toLowerCase(doc.title);
    entry.id = doc.id;
    int position = findPosition(entry.title, entry.id);
    titles.insert(titles.begin() + position, entry);
    return true;
}

Document* DocumentManager::searchDocument(const std::string& id)
{
    return tree.search(toUpperCase(trim(id)));
}

std::vector<Document*> DocumentManager::searchByTitle(const std::string& text)
{
    std::vector<Document*> found;
    std::string searchText = toLowerCase(trim(text));
    if (searchText.empty())
    {
        return found;
    }

    // Binary search for the first title that is >= the search text.
    // Because the array is sorted, all titles starting with the search text
    // are next to each other from this position onwards.
    int position = findPosition(searchText, "");
    while (position < (int)titles.size() && startsWith(titles[position].title, searchText))
    {
        Document* doc = tree.search(titles[position].id);
        if (doc != nullptr)
        {
            found.push_back(doc);
        }
        position++;
    }
    return found;
}

bool DocumentManager::deleteDocument(const std::string& rawId)
{
    std::string id = toUpperCase(trim(rawId));
    Document* doc = tree.search(id);
    if (doc == nullptr)
    {
        return false;
    }

    // Remove from the title array (find its position with binary search).
    int position = findPosition(toLowerCase(doc->title), id);
    if (position < (int)titles.size() && titles[position].id == id)
    {
        titles.erase(titles.begin() + position);
    }

    // Remove from the BST.
    return tree.remove(id);
}

// ---------------------------------------------------------------------------
// Sorting and display
// ---------------------------------------------------------------------------

std::vector<Document*> DocumentManager::sortDocuments(DocSortKey key)
{
    std::vector<Document*> docs = tree.inOrder();
    mergeSortDocuments(docs, key);
    return docs;
}

void DocumentManager::displayDocuments(const std::vector<Document*>& docs)
{
    if (docs.empty())
    {
        std::cout << "  (no documents)\n";
        return;
    }
    std::cout << "  " << padRight("ID", 5) << padRight("Title", 28) << padRight("Owner", 7)
              << padRight("Level", 13) << "Status\n";
    std::cout << "  " << std::string(72, '-') << "\n";

    for (int i = 0; i < (int)docs.size(); i++)
    {
        Document* d = docs[i];
        std::string status = "ok";
        if (d->leaked)
        {
            status = "LEAKED (found with " + d->foundHolder + ")";
        }
        std::cout << "  " << padRight(d->id, 5) << padRight(d->title, 28) << padRight(d->ownerId, 7)
                  << padRight(levelName(d->level), 13) << status << "\n";
    }
}

// ---------------------------------------------------------------------------
// Other helpers
// ---------------------------------------------------------------------------

std::vector<Document*> DocumentManager::allDocuments()
{
    return tree.inOrder();
}

// Looks at all IDs like D07, D20 and returns the next number (D21).
std::string DocumentManager::nextDocumentId()
{
    int biggest = 0;
    std::vector<Document*> docs = tree.inOrder();
    for (int i = 0; i < (int)docs.size(); i++)
    {
        std::string id = docs[i]->id;
        if (id.size() < 2 || id[0] != 'D')
        {
            continue;
        }
        bool restAreDigits = true;
        for (int j = 1; j < (int)id.size(); j++)
        {
            if (!std::isdigit((unsigned char)id[j]))
            {
                restAreDigits = false;
            }
        }
        if (restAreDigits && toInt(id.substr(1)) > biggest)
        {
            biggest = toInt(id.substr(1));
        }
    }

    std::string number = std::to_string(biggest + 1);
    if (number.size() < 2)
    {
        number = "0" + number;
    }
    return "D" + number;
}

int DocumentManager::count()
{
    return tree.size();
}

int DocumentManager::treeHeight()
{
    return tree.height();
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------

// File format, one document per line:
// id|title|owner|level|leaked|foundHolder|leakedAt
bool DocumentManager::saveDocuments(const std::string& fileName)
{
    std::ofstream file(fileName);
    if (!file)
    {
        return false;
    }
    std::vector<Document*> docs = tree.inOrder();
    for (int i = 0; i < (int)docs.size(); i++)
    {
        Document* d = docs[i];
        int leaked = 0;
        if (d->leaked)
        {
            leaked = 1;
        }
        std::string holder = d->foundHolder;
        if (holder.empty())
        {
            holder = "-";
        }
        file << d->id << "|" << d->title << "|" << d->ownerId << "|" << levelToNumber(d->level)
             << "|" << leaked << "|" << holder << "|" << d->leakedAt << "\n";
    }
    return true;
}

bool DocumentManager::loadDocuments(const std::string& fileName)
{
    std::ifstream file(fileName);
    if (!file)
    {
        return false;
    }
    clear();

    // 1. Read every document from the file into a list.
    std::vector<Document> loaded;
    std::string line;
    while (std::getline(file, line))
    {
        if (trim(line).empty() || line[0] == '#')
        {
            continue;
        }
        std::vector<std::string> parts = splitLine(line, '|');
        if (parts.size() < 7)
        {
            continue;
        }
        Document d;
        d.id = parts[0];
        d.title = parts[1];
        d.ownerId = parts[2];
        d.level = numberToLevel(toInt(parts[3]));
        d.leaked = (parts[4] == "1");
        d.foundHolder = parts[5];
        if (d.foundHolder == "-")
        {
            d.foundHolder = "";
        }
        d.leakedAt = toLongLong(parts[6]);
        loaded.push_back(d);
    }

    // 2. The file is saved in ID order. Inserting sorted IDs would make the BST
    //    one long chain, so we shuffle the list first (Fisher-Yates shuffle).
    //    A fixed starting number (seed) gives the same order every time.
    std::srand(2026);
    for (int i = (int)loaded.size() - 1; i > 0; i--)
    {
        int j = std::rand() % (i + 1);
        Document temp = loaded[i];
        loaded[i] = loaded[j];
        loaded[j] = temp;
    }

    // 3. Insert them into the BST and the title array.
    std::string error;
    for (int i = 0; i < (int)loaded.size(); i++)
    {
        addDocument(loaded[i], error);
    }
    return true;
}

void DocumentManager::clear()
{
    tree.clear();
    titles.clear();
}
