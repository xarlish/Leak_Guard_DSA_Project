// DepartmentTree.cpp - Member 2 (Zarlish Nazzad)

#include "DepartmentTree.h"

#include <fstream>
#include <iostream>

#include "../Member1/UserManager.h"
#include "../common/Utils.h"

DepartmentTree::DepartmentTree()
{
    root = makeNode(ORG_ROOT, true);
}

DepartmentTree::~DepartmentTree()
{
    deleteAll(root);
}

TreeNode* DepartmentTree::makeNode(const std::string& name, bool isDepartment)
{
    TreeNode* node = new TreeNode;
    node->name = name;
    node->isDepartment = isDepartment;
    node->firstChild = nullptr;
    node->nextSibling = nullptr;
    return node;
}

// Deletes a node, all its children and all its later siblings.
void DepartmentTree::deleteAll(TreeNode* node)
{
    if (node == nullptr)
    {
        return;
    }
    deleteAll(node->firstChild);
    deleteAll(node->nextSibling);
    delete node;
}

void DepartmentTree::clear()
{
    deleteAll(root);
    root = makeNode(ORG_ROOT, true);
}

// ---------------------------------------------------------------------------
// Finding and adding
// ---------------------------------------------------------------------------

// Recursive search for a department by name.
TreeNode* DepartmentTree::findDepartment(TreeNode* node, const std::string& lowerCaseName)
{
    if (node == nullptr || !node->isDepartment)
    {
        return nullptr;
    }
    if (toLowerCase(node->name) == lowerCaseName)
    {
        return node;
    }
    // Search inside every child.
    TreeNode* child = node->firstChild;
    while (child != nullptr)
    {
        TreeNode* found = findDepartment(child, lowerCaseName);
        if (found != nullptr)
        {
            return found;
        }
        child = child->nextSibling;
    }
    return nullptr;
}

std::string DepartmentTree::findDepartmentName(const std::string& name)
{
    TreeNode* node = findDepartment(root, toLowerCase(trim(name)));
    if (node == nullptr)
    {
        return "";
    }
    return node->name;
}

// Adds the child at the END of the parent's children, so the order is kept.
void DepartmentTree::addChild(TreeNode* parent, TreeNode* child)
{
    if (parent->firstChild == nullptr)
    {
        parent->firstChild = child;
        return;
    }
    TreeNode* last = parent->firstChild;
    while (last->nextSibling != nullptr)
    {
        last = last->nextSibling;
    }
    last->nextSibling = child;
}

bool DepartmentTree::addDepartment(const std::string& name, const std::string& parent)
{
    std::string cleanName = removeBars(name);
    if (cleanName.empty())
    {
        return false;
    }
    if (findDepartment(root, toLowerCase(cleanName)) != nullptr)
    {
        return false;  // a department with this name already exists
    }
    TreeNode* parentNode = findDepartment(root, toLowerCase(trim(parent)));
    if (parentNode == nullptr)
    {
        return false;
    }
    addChild(parentNode, makeNode(cleanName, true));
    return true;
}

// ---------------------------------------------------------------------------
// Employees
// ---------------------------------------------------------------------------

// Finds the employee's node anywhere under "department", unlinks it from the
// tree and returns it. Returns nullptr if not found.
TreeNode* DepartmentTree::takeOutEmployee(TreeNode* department, const std::string& userId)
{
    // 1. Look at the direct children.
    TreeNode* previous = nullptr;
    TreeNode* child = department->firstChild;
    while (child != nullptr)
    {
        if (!child->isDepartment && child->name == userId)
        {
            // Unlink the node from the list of children.
            if (previous == nullptr)
            {
                department->firstChild = child->nextSibling;
            }
            else
            {
                previous->nextSibling = child->nextSibling;
            }
            child->nextSibling = nullptr;
            return child;
        }
        previous = child;
        child = child->nextSibling;
    }

    // 2. Look inside the sub-departments (recursion).
    child = department->firstChild;
    while (child != nullptr)
    {
        if (child->isDepartment)
        {
            TreeNode* found = takeOutEmployee(child, userId);
            if (found != nullptr)
            {
                return found;
            }
        }
        child = child->nextSibling;
    }
    return nullptr;
}

bool DepartmentTree::assignToDepartment(const std::string& userId, const std::string& department)
{
    TreeNode* departmentNode = findDepartment(root, toLowerCase(trim(department)));
    if (departmentNode == nullptr || departmentNode == root)
    {
        return false;
    }

    // If the employee is already in the tree, move the same node.
    TreeNode* employeeNode = takeOutEmployee(root, userId);
    if (employeeNode == nullptr)
    {
        employeeNode = makeNode(userId, false);
    }
    addChild(departmentNode, employeeNode);
    return true;
}

bool DepartmentTree::removeEmployee(const std::string& userId)
{
    TreeNode* employeeNode = takeOutEmployee(root, userId);
    if (employeeNode == nullptr)
    {
        return false;
    }
    delete employeeNode;
    return true;
}

void DepartmentTree::buildHierarchy(UserManager& users)
{
    std::vector<User*> list = users.allUsers();
    for (int i = 0; i < (int)list.size(); i++)
    {
        User* user = list[i];
        if (user->department.empty())
        {
            continue;
        }
        // Create the department if the departments file did not have it.
        if (findDepartmentName(user->department).empty())
        {
            addDepartment(user->department, ORG_ROOT);
        }
        assignToDepartment(user->id, user->department);
    }
}

// ---------------------------------------------------------------------------
// Recursive traversals
// ---------------------------------------------------------------------------

// Counts employee nodes under a node.
int DepartmentTree::countUnder(TreeNode* node)
{
    if (node == nullptr)
    {
        return 0;
    }
    if (!node->isDepartment)
    {
        return 1;  // an employee counts as one
    }
    int total = 0;
    TreeNode* child = node->firstChild;
    while (child != nullptr)
    {
        total = total + countUnder(child);
        child = child->nextSibling;
    }
    return total;
}

int DepartmentTree::countEmployees(const std::string& department)
{
    TreeNode* node = findDepartment(root, toLowerCase(trim(department)));
    if (node == nullptr)
    {
        return -1;
    }
    return countUnder(node);
}

void DepartmentTree::collectEmployees(TreeNode* node, std::vector<std::string>& list)
{
    if (node == nullptr)
    {
        return;
    }
    if (!node->isDepartment)
    {
        list.push_back(node->name);
        return;
    }
    TreeNode* child = node->firstChild;
    while (child != nullptr)
    {
        collectEmployees(child, list);
        child = child->nextSibling;
    }
}

std::vector<std::string> DepartmentTree::employeesUnder(const std::string& department)
{
    std::vector<std::string> list;
    TreeNode* node = findDepartment(root, toLowerCase(trim(department)));
    collectEmployees(node, list);
    return list;
}

// Pre-order: a department is added before its sub-departments.
void DepartmentTree::collectDepartments(TreeNode* node, std::vector<std::string>& names,
                                        std::vector<std::string>& parents)
{
    TreeNode* child = node->firstChild;
    while (child != nullptr)
    {
        if (child->isDepartment)
        {
            names.push_back(child->name);
            parents.push_back(node->name);
            collectDepartments(child, names, parents);
        }
        child = child->nextSibling;
    }
}

std::vector<std::string> DepartmentTree::departmentNames()
{
    std::vector<std::string> names;
    std::vector<std::string> parents;
    collectDepartments(root, names, parents);
    return names;
}

void DepartmentTree::printNode(TreeNode* node, int depth, UserManager& users)
{
    std::string indent(depth * 4, ' ');

    if (node->isDepartment)
    {
        int people = countUnder(node);
        std::string word = " people";
        if (people == 1)
        {
            word = " person";
        }
        std::cout << "  " << indent << "[" << node->name << "]  (" << people << word << ")\n";
        TreeNode* child = node->firstChild;
        while (child != nullptr)
        {
            printNode(child, depth + 1, users);
            child = child->nextSibling;
        }
        return;
    }

    // Employee node
    std::cout << "  " << indent << "- " << padRight(node->name, 4);
    User* user = users.findUser(node->name);
    if (user != nullptr)
    {
        std::cout << padRight(user->name, 16) << "(" << roleName(user->role) << ", "
                  << levelName(user->clearance);
        if (user->blocked)
        {
            std::cout << ", BLOCKED";
        }
        std::cout << ")";
    }
    std::cout << "\n";
}

void DepartmentTree::displayHierarchy(UserManager& users)
{
    printNode(root, 0, users);
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------

// File format: department|parent
// Parents are written before their children, so loading works line by line.
// (Employees are not saved here; they come from each user's department.)
bool DepartmentTree::saveDepartments(const std::string& fileName)
{
    std::ofstream file(fileName);
    if (!file)
    {
        return false;
    }
    std::vector<std::string> names;
    std::vector<std::string> parents;
    collectDepartments(root, names, parents);
    for (int i = 0; i < (int)names.size(); i++)
    {
        file << names[i] << "|" << parents[i] << "\n";
    }
    return true;
}

bool DepartmentTree::loadDepartments(const std::string& fileName)
{
    std::ifstream file(fileName);
    if (!file)
    {
        return false;
    }
    clear();
    std::string line;
    while (std::getline(file, line))
    {
        if (trim(line).empty() || line[0] == '#')
        {
            continue;
        }
        std::vector<std::string> parts = splitLine(line, '|');
        if (parts.size() >= 2)
        {
            addDepartment(parts[0], parts[1]);
        }
    }
    return true;
}
