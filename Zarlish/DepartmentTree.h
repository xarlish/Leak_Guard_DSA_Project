// DepartmentTree.h - Member 2 (Zarlish Nazzad)
// Feature 3: Department Hierarchy.
//
// Our own GENERAL tree:  Organization -> Department -> (Sub-department) -> Employee
//
// It is stored as "first child / next sibling": every node has only two
// pointers - one to its first child and one to its next brother/sister.
// This lets a node have any number of children.
//
//   Organization
//     |
//   Engineering ---> Finance ---> Human Resources      (next sibling)
//     |
//   E01 ---> E02 ---> Cloud Team                       (first child, then siblings)
//
// Searching, displaying, counting and collecting all use recursion. O(n) each.

#ifndef DEPARTMENT_TREE_H
#define DEPARTMENT_TREE_H

#include <string>
#include <vector>

#include "../common/Models.h"

class UserManager;

struct TreeNode
{
    std::string name;       // department name, or the user ID of an employee
    bool isDepartment;
    TreeNode* firstChild;
    TreeNode* nextSibling;
};

class DepartmentTree
{
public:
    DepartmentTree();
    ~DepartmentTree();

    bool addDepartment(const std::string& name, const std::string& parent);
    // Returns the department name as stored (search ignores capitals), or "" if not found.
    std::string findDepartmentName(const std::string& name);
    // Puts an employee under a department. If already somewhere, moves him/her.
    bool assignToDepartment(const std::string& userId, const std::string& department);
    bool removeEmployee(const std::string& userId);

    // Builds the tree from every user's department.
    void buildHierarchy(UserManager& users);
    // Prints the whole tree (recursive traversal).
    void displayHierarchy(UserManager& users);
    // Number of employees under a department, including sub-departments. -1 if not found.
    int countEmployees(const std::string& department);
    // IDs of all employees under a department, including sub-departments.
    std::vector<std::string> employeesUnder(const std::string& department);
    // Names of all departments (not the root).
    std::vector<std::string> departmentNames();

    bool saveDepartments(const std::string& fileName);
    bool loadDepartments(const std::string& fileName);
    void clear();

private:
    TreeNode* root;

    TreeNode* makeNode(const std::string& name, bool isDepartment);
    TreeNode* findDepartment(TreeNode* node, const std::string& lowerCaseName);
    void addChild(TreeNode* parent, TreeNode* child);
    TreeNode* takeOutEmployee(TreeNode* department, const std::string& userId);
    int countUnder(TreeNode* node);
    void collectEmployees(TreeNode* node, std::vector<std::string>& list);
    void collectDepartments(TreeNode* node, std::vector<std::string>& names,
                            std::vector<std::string>& parents);
    void printNode(TreeNode* node, int depth, UserManager& users);
    void deleteAll(TreeNode* node);
};

#endif
