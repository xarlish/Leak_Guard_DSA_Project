// UserManager.h - Member 1 (Nawal Aamer)
// Feature 1: Registration and Login of Users.
//
// Data structures used:
//   std::unordered_map (hash map)  user ID -> User record.
//                                  Finding a user is O(1) on average, so login
//                                  and the duplicate-ID check are fast.
//   std::vector (array)            all user IDs in the order they registered.
//                                  Used to list users and for linear search by name.

#ifndef USER_MANAGER_H
#define USER_MANAGER_H

#include <string>
#include <unordered_map>
#include <vector>

#include "../common/Models.h"

class UserManager
{
public:
    // Turns a password into a number (hash) so we never store the real password.
    static unsigned long long hashPassword(const std::string& password);

    // A valid ID is 1-10 letters or digits (EXTERNAL and SYSTEM are reserved).
    static bool isValidId(const std::string& id);

    // True if this ID is already used. O(1) average (hash map).
    bool checkDuplicate(const std::string& id);

    // Adds a new user. Returns false and fills "error" if something is wrong.
    bool registerUser(User user, const std::string& password, std::string& error);

    // Checks ID and password. Returns the user, or nullptr with the reason.
    User* login(const std::string& id, const std::string& password, std::string& reason);

    // Finds a user by ID. Returns nullptr if not found. O(1) average.
    User* findUser(const std::string& id);

    // Removes a user from the hash map and from the array.
    bool deleteUser(const std::string& id);

    // Linear search: users whose name contains the given text. O(n).
    std::vector<User*> searchByName(const std::string& text);

    std::vector<User*> allUsers();               // in registration order
    std::vector<std::string> idsWithRole(Role role);
    int count();

    bool saveUsers(const std::string& fileName);
    bool loadUsers(const std::string& fileName);
    void clear();

private:
    std::unordered_map<std::string, User> users;  // hash map: ID -> User
    std::vector<std::string> userIds;             // array of IDs in registration order
};

#endif
