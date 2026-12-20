// UserManager.cpp - Member 1 (Nawal Aamer)

#include "UserManager.h"

#include <cctype>
#include <cstdlib>
#include <fstream>

#include "../common/Utils.h"

// We use our own simple hash function (called FNV-1a) instead of std::hash.
// std::hash can give different numbers on different compilers, so a file
// saved on one laptop would not work on another.
// (Real systems use special slow hashes like bcrypt; this is coursework.)
unsigned long long UserManager::hashPassword(const std::string& password)
{
    unsigned long long hash = 1469598103934665603ULL;
    for (int i = 0; i < (int)password.size(); i++)
    {
        hash = hash ^ (unsigned char)password[i];
        hash = hash * 1099511628211ULL;
    }
    return hash;
}

bool UserManager::isValidId(const std::string& id)
{
    if (id.empty() || id.size() > 10)
    {
        return false;
    }
    if (id == EXTERNAL_ID || id == SYSTEM_ID)
    {
        return false;
    }
    for (int i = 0; i < (int)id.size(); i++)
    {
        if (!std::isalnum((unsigned char)id[i]))
        {
            return false;
        }
    }
    return true;
}

bool UserManager::checkDuplicate(const std::string& id)
{
    if (users.count(id) > 0)
    {
        return true;
    }
    return false;
}

bool UserManager::registerUser(User user, const std::string& password, std::string& error)
{
    user.id = toUpperCase(trim(user.id));
    user.name = removeBars(user.name);
    user.department = removeBars(user.department);

    if (!isValidId(user.id))
    {
        error = "User ID must be 1-10 letters or digits (EXTERNAL and SYSTEM are reserved).";
        return false;
    }
    if (checkDuplicate(user.id))
    {
        error = "User ID " + user.id + " already exists.";
        return false;
    }
    if (user.name.empty())
    {
        error = "Name cannot be empty.";
        return false;
    }
    if (password.empty())
    {
        error = "Password cannot be empty.";
        return false;
    }

    user.passwordHash = hashPassword(password);
    users[user.id] = user;
    userIds.push_back(user.id);
    return true;
}

User* UserManager::login(const std::string& id, const std::string& password, std::string& reason)
{
    User* user = findUser(toUpperCase(trim(id)));
    if (user == nullptr)
    {
        reason = "No user with that ID.";
        return nullptr;
    }
    if (user->passwordHash != hashPassword(password))
    {
        reason = "Wrong password.";
        return nullptr;
    }
    if (user->blocked)
    {
        reason = "This account has been blocked.";
        return nullptr;
    }
    return user;
}

User* UserManager::findUser(const std::string& id)
{
    if (users.count(id) == 0)
    {
        return nullptr;
    }
    return &users[id];
}

bool UserManager::deleteUser(const std::string& id)
{
    if (users.count(id) == 0)
    {
        return false;
    }
    users.erase(id);

    // Also remove the ID from the array (linear search for its position).
    for (int i = 0; i < (int)userIds.size(); i++)
    {
        if (userIds[i] == id)
        {
            userIds.erase(userIds.begin() + i);
            break;
        }
    }
    return true;
}

std::vector<User*> UserManager::searchByName(const std::string& text)
{
    std::vector<User*> found;
    std::string searchText = toLowerCase(trim(text));

    // Linear search: check every user one by one.
    for (int i = 0; i < (int)userIds.size(); i++)
    {
        User* user = &users[userIds[i]];
        std::string name = toLowerCase(user->name);
        if (name.find(searchText) != std::string::npos)
        {
            found.push_back(user);
        }
    }
    return found;
}

std::vector<User*> UserManager::allUsers()
{
    std::vector<User*> list;
    for (int i = 0; i < (int)userIds.size(); i++)
    {
        list.push_back(&users[userIds[i]]);
    }
    return list;
}

std::vector<std::string> UserManager::idsWithRole(Role role)
{
    std::vector<std::string> list;
    for (int i = 0; i < (int)userIds.size(); i++)
    {
        if (users[userIds[i]].role == role)
        {
            list.push_back(userIds[i]);
        }
    }
    return list;
}

int UserManager::count()
{
    return (int)userIds.size();
}

// File format, one user per line:
// id|name|ROLE|department|level|passwordHash|blocked
bool UserManager::saveUsers(const std::string& fileName)
{
    std::ofstream file(fileName);
    if (!file)
    {
        return false;
    }
    for (int i = 0; i < (int)userIds.size(); i++)
    {
        User& u = users[userIds[i]];
        int blocked = 0;
        if (u.blocked)
        {
            blocked = 1;
        }
        file << u.id << "|" << u.name << "|" << roleCode(u.role) << "|" << u.department << "|"
             << levelToNumber(u.clearance) << "|" << u.passwordHash << "|" << blocked << "\n";
    }
    return true;
}

bool UserManager::loadUsers(const std::string& fileName)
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
            continue;  // skip empty lines and comments
        }
        std::vector<std::string> parts = splitLine(line, '|');
        if (parts.size() < 7)
        {
            continue;
        }

        User u;
        u.id = parts[0];
        u.name = parts[1];
        if (!codeToRole(parts[2], u.role))
        {
            continue;
        }
        u.department = parts[3];
        u.clearance = numberToLevel(toInt(parts[4]));
        u.passwordHash = std::strtoull(parts[5].c_str(), nullptr, 10);
        u.blocked = (parts[6] == "1");

        if (isValidId(u.id) && !checkDuplicate(u.id))
        {
            users[u.id] = u;
            userIds.push_back(u.id);
        }
    }
    return true;
}

void UserManager::clear()
{
    users.clear();
    userIds.clear();
}
