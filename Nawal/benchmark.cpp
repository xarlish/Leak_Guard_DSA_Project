// benchmark.cpp - timing experiments for the report (proposal section 7).
//
// Measures, on 1,000 / 10,000 / 100,000 records:
//   1. merge sort vs insertion sort vs bubble sort (std::sort as a baseline)
//   2. BST search vs linear search
//   3. BST built from sorted IDs vs shuffled IDs (worst case vs average case)
//   4. binary search by title vs linear search by title
//
// The three sorting algorithms are the same as in the project, written here
// for plain numbers so all of them sort exactly the same data.
// Results are printed and saved to benchmark_results.txt.

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "../src/Member1/DocumentBST.h"
#include "../src/Member1/DocumentManager.h"
#include "../src/common/Utils.h"

std::ostringstream results;   // everything printed is also saved to the file

void print(const std::string& text)
{
    std::cout << text;
    results << text;
}

// Time since "start" in milliseconds.
double millisecondsSince(std::chrono::steady_clock::time_point start)
{
    std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();
    std::chrono::duration<double, std::milli> passed = end - start;
    return passed.count();
}

std::string formatMs(double ms)
{
    std::ostringstream out;
    out.setf(std::ios::fixed);
    out.precision(3);
    out << ms << " ms";
    return out.str();
}

// ---------------------------------------------------------------------------
// The three sorting algorithms on numbers
// ---------------------------------------------------------------------------

void mergeNumbers(std::vector<int>& a, int left, int middle, int right)
{
    std::vector<int> merged;
    int i = left;
    int j = middle + 1;
    while (i <= middle && j <= right)
    {
        if (a[j] < a[i])
        {
            merged.push_back(a[j]);
            j++;
        }
        else
        {
            merged.push_back(a[i]);
            i++;
        }
    }
    while (i <= middle)
    {
        merged.push_back(a[i]);
        i++;
    }
    while (j <= right)
    {
        merged.push_back(a[j]);
        j++;
    }
    for (int k = 0; k < (int)merged.size(); k++)
    {
        a[left + k] = merged[k];
    }
}

void mergeSortNumbers(std::vector<int>& a, int left, int right)
{
    if (left >= right)
    {
        return;
    }
    int middle = (left + right) / 2;
    mergeSortNumbers(a, left, middle);
    mergeSortNumbers(a, middle + 1, right);
    mergeNumbers(a, left, middle, right);
}

void insertionSortNumbers(std::vector<int>& a)
{
    for (int i = 1; i < (int)a.size(); i++)
    {
        int current = a[i];
        int j = i - 1;
        while (j >= 0 && a[j] > current)
        {
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = current;
    }
}

void bubbleSortNumbers(std::vector<int>& a)
{
    int n = (int)a.size();
    for (int pass = 0; pass < n - 1; pass++)
    {
        bool swapped = false;
        for (int j = 0; j < n - 1 - pass; j++)
        {
            if (a[j] > a[j + 1])
            {
                int temp = a[j];
                a[j] = a[j + 1];
                a[j + 1] = temp;
                swapped = true;
            }
        }
        if (!swapped)
        {
            break;
        }
    }
}

bool isSorted(const std::vector<int>& a)
{
    for (int i = 1; i < (int)a.size(); i++)
    {
        if (a[i - 1] > a[i])
        {
            return false;
        }
    }
    return true;
}

// A random number between 0 and about one billion (rand() alone is too small on Windows).
int bigRandom()
{
    return (std::rand() % 32768) * 32768 + (std::rand() % 32768);
}

std::vector<int> randomNumbers(int n)
{
    std::vector<int> list;
    for (int i = 0; i < n; i++)
    {
        list.push_back(bigRandom());
    }
    return list;
}

// Makes IDs like D000001 so that text order is the same as number order.
std::string makeId(int number)
{
    std::string digits = std::to_string(number);
    while (digits.size() < 6)
    {
        digits = "0" + digits;
    }
    return "D" + digits;
}

void shuffleNumbers(std::vector<int>& list)
{
    for (int i = (int)list.size() - 1; i > 0; i--)
    {
        int j = bigRandom() % (i + 1);
        int temp = list[i];
        list[i] = list[j];
        list[j] = temp;
    }
}

// ---------------------------------------------------------------------------
// Experiments
// ---------------------------------------------------------------------------

void sortingExperiment(int n, bool runSlowOnes)
{
    std::vector<int> original = randomNumbers(n);
    print("  n = " + std::to_string(n) + "\n");

    std::vector<int> a = original;
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    mergeSortNumbers(a, 0, (int)a.size() - 1);
    double t = millisecondsSince(start);
    print("    merge sort      " + formatMs(t) + "\n");
    if (!isSorted(a))
    {
        print("    (warning: merge sort result is NOT sorted!)\n");
    }

    if (runSlowOnes)
    {
        a = original;
        start = std::chrono::steady_clock::now();
        insertionSortNumbers(a);
        t = millisecondsSince(start);
        print("    insertion sort  " + formatMs(t) + "\n");

        a = original;
        start = std::chrono::steady_clock::now();
        bubbleSortNumbers(a);
        t = millisecondsSince(start);
        print("    bubble sort     " + formatMs(t) + "\n");
    }
    else
    {
        print("    insertion sort  skipped (O(n^2): too slow for this size; run with --full)\n");
        print("    bubble sort     skipped (O(n^2): too slow for this size; run with --full)\n");
    }

    a = original;
    start = std::chrono::steady_clock::now();
    std::sort(a.begin(), a.end());
    t = millisecondsSince(start);
    print("    std::sort       " + formatMs(t) + "  (baseline)\n");
}

void searchExperiment(int n)
{
    // Build a BST in shuffled order and a plain array of the same documents.
    std::vector<int> numbers;
    for (int i = 1; i <= n; i++)
    {
        numbers.push_back(i);
    }
    shuffleNumbers(numbers);

    DocumentBST tree;
    std::vector<Document> array;
    for (int i = 0; i < n; i++)
    {
        Document d;
        d.id = makeId(numbers[i]);
        d.title = "x";
        tree.insert(d);
        array.push_back(d);
    }

    const int searches = 2000;
    std::vector<std::string> targets;
    for (int i = 0; i < searches; i++)
    {
        targets.push_back(makeId(1 + bigRandom() % n));
    }

    int found = 0;
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    for (int i = 0; i < searches; i++)
    {
        if (tree.search(targets[i]) != nullptr)
        {
            found++;
        }
    }
    double bstTime = millisecondsSince(start);

    start = std::chrono::steady_clock::now();
    for (int i = 0; i < searches; i++)
    {
        for (int j = 0; j < (int)array.size(); j++)
        {
            if (array[j].id == targets[i])
            {
                found++;
                break;
            }
        }
    }
    double linearTime = millisecondsSince(start);

    print("  n = " + std::to_string(n) + "  (" + std::to_string(searches) + " searches, BST height " +
          std::to_string(tree.height()) + ")\n");
    print("    BST search      " + formatMs(bstTime) + "\n");
    print("    linear search   " + formatMs(linearTime) + "\n");
    if (found != 2 * searches)
    {
        print("    (warning: some searches failed)\n");
    }
}

void bstShapeExperiment(int n, bool includeSorted)
{
    std::vector<int> numbers;
    for (int i = 1; i <= n; i++)
    {
        numbers.push_back(i);
    }

    print("  n = " + std::to_string(n) + "\n");

    if (includeSorted)
    {
        DocumentBST sortedTree;
        std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
        for (int i = 0; i < n; i++)
        {
            Document d;
            d.id = makeId(numbers[i]);
            sortedTree.insert(d);
        }
        double t = millisecondsSince(start);
        print("    sorted IDs:   build " + formatMs(t) + ", height " +
              std::to_string(sortedTree.height()) + "  (worst case: a chain)\n");
    }
    else
    {
        print("    sorted IDs:   skipped (building a chain of this size is O(n^2) and too slow)\n");
    }

    shuffleNumbers(numbers);
    DocumentBST shuffledTree;
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    for (int i = 0; i < n; i++)
    {
        Document d;
        d.id = makeId(numbers[i]);
        shuffledTree.insert(d);
    }
    double t = millisecondsSince(start);
    print("    shuffled IDs: build " + formatMs(t) + ", height " +
          std::to_string(shuffledTree.height()) + "\n");
}

void titleSearchExperiment(int n)
{
    // Shuffle the IDs so the BST inside DocumentManager stays balanced.
    std::vector<int> numbers;
    for (int i = 1; i <= n; i++)
    {
        numbers.push_back(i);
    }
    shuffleNumbers(numbers);

    DocumentManager docs;
    std::vector<std::string> titles;
    std::string error;
    for (int i = 0; i < n; i++)
    {
        Document d;
        d.id = makeId(numbers[i]);
        d.title = "Title " + std::to_string(bigRandom());
        docs.addDocument(d, error);
        titles.push_back(d.title);
    }
    std::vector<Document*> all = docs.allDocuments();

    const int searches = 2000;
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    for (int i = 0; i < searches; i++)
    {
        docs.searchByTitle(titles[bigRandom() % n]);
    }
    double binaryTime = millisecondsSince(start);

    start = std::chrono::steady_clock::now();
    for (int i = 0; i < searches; i++)
    {
        std::string target = toLowerCase(titles[bigRandom() % n]);
        for (int j = 0; j < (int)all.size(); j++)
        {
            if (toLowerCase(all[j]->title) == target)
            {
                break;
            }
        }
    }
    double linearTime = millisecondsSince(start);

    print("  n = " + std::to_string(n) + "  (" + std::to_string(searches) + " searches)\n");
    print("    binary search   " + formatMs(binaryTime) + "\n");
    print("    linear search   " + formatMs(linearTime) + "\n");
}

int main(int argc, char* argv[])
{
    bool full = false;
    if (argc > 1 && std::string(argv[1]) == "--full")
    {
        full = true;
    }
    std::srand(12345);

    int sizes[3] = {1000, 10000, 100000};

    print("TIMING EXPERIMENTS  (" + formatTime(currentTime()) + ")\n\n");

    print("1. SORTING random numbers\n");
    for (int i = 0; i < 3; i++)
    {
        bool runSlowOnes = (sizes[i] <= 10000) || full;
        sortingExperiment(sizes[i], runSlowOnes);
    }

    print("\n2. SEARCH BY ID: BST vs linear search\n");
    for (int i = 0; i < 3; i++)
    {
        searchExperiment(sizes[i]);
    }

    print("\n3. BST SHAPE: sorted vs shuffled insertion order\n");
    for (int i = 0; i < 3; i++)
    {
        bool includeSorted = (sizes[i] <= 10000);
        bstShapeExperiment(sizes[i], includeSorted);
    }

    print("\n4. SEARCH BY TITLE: binary search vs linear search\n");
    for (int i = 0; i < 3; i++)
    {
        titleSearchExperiment(sizes[i]);
    }

    std::ofstream file("benchmark_results.txt");
    file << results.str();
    std::cout << "\nSaved to benchmark_results.txt\n";
    return 0;
}
