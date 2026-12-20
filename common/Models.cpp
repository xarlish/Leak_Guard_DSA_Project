// Models.cpp
// Helper functions for the shared records.

#include "Models.h"

int levelToNumber(Level level)
{
    return (int)level;
}

Level numberToLevel(int number)
{
    if (number <= 0)
    {
        return Level::Public;
    }
    if (number == 1)
    {
        return Level::Internal;
    }
    if (number == 2)
    {
        return Level::Confidential;
    }
    return Level::TopSecret;
}

std::string levelName(Level level)
{
    if (level == Level::Public)
    {
        return "Public";
    }
    if (level == Level::Internal)
    {
        return "Internal";
    }
    if (level == Level::Confidential)
    {
        return "Confidential";
    }
    return "Top Secret";
}

bool isSensitive(Level level)
{
    if (level == Level::Confidential || level == Level::TopSecret)
    {
        return true;
    }
    return false;
}

std::string roleName(Role role)
{
    if (role == Role::Admin)
    {
        return "Admin";
    }
    if (role == Role::SecurityOfficer)
    {
        return "Security Officer";
    }
    return "Employee";
}

std::string roleCode(Role role)
{
    if (role == Role::Admin)
    {
        return "ADMIN";
    }
    if (role == Role::SecurityOfficer)
    {
        return "OFFICER";
    }
    return "EMPLOYEE";
}

bool codeToRole(const std::string& code, Role& role)
{
    if (code == "ADMIN")
    {
        role = Role::Admin;
        return true;
    }
    if (code == "OFFICER")
    {
        role = Role::SecurityOfficer;
        return true;
    }
    if (code == "EMPLOYEE")
    {
        role = Role::Employee;
        return true;
    }
    return false;
}
