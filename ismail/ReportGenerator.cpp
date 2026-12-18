// ReportGenerator.cpp - Member 3 (M. Ismail Ahmed)

#include "ReportGenerator.h"

#include <fstream>
#include <sstream>
#include <vector>

#include "../Member1/UserManager.h"
#include "../Member2/DepartmentTree.h"
#include "../Member2/SimpleSorts.h"
#include "../common/Utils.h"
#include "LeakMonitor.h"

ReportGenerator::ReportGenerator(UserManager& usersRef, DepartmentTree& treeRef,
                                 LeakMonitor& monitorRef)
    : users(usersRef), tree(treeRef), monitor(monitorRef)
{
}

// Adds up the risk of every employee under the department (the tree collects
// the employees recursively, including sub-departments).
int ReportGenerator::departmentRisk(const std::string& department, long long now)
{
    std::vector<std::string> employees = tree.employeesUnder(department);
    int total = 0;
    for (int i = 0; i < (int)employees.size(); i++)
    {
        total = total + monitor.calculateRisk(employees[i], now);
    }
    return total;
}

std::string ReportGenerator::generateReport(const std::string& investigationsFile)
{
    long long now = currentTime();
    std::ostringstream out;   // we build the report text here

    out << "==================================================================\n";
    out << "  SECURITY REPORT\n";
    out << "  Generated: " << formatTime(now) << "\n";
    out << "==================================================================\n\n";

    // ----- 1. Alerts -----
    std::vector<Alert> waiting = monitor.pendingAlerts();
    std::vector<Alert> history = monitor.alertHistory();
    int resolved = 0;
    for (int i = 0; i < (int)history.size(); i++)
    {
        if (history[i].status == "RESOLVED")
        {
            resolved++;
        }
    }
    out << "1. ALERTS\n";
    out << "   Waiting: " << waiting.size() << "   Processed: " << history.size()
        << "   Resolved: " << resolved << "\n";
    for (int i = 0; i < (int)waiting.size(); i++)
    {
        out << "   #" << waiting[i].id << " " << padRight(waiting[i].type, 8)
            << padRight(waiting[i].status, 9) << "officer " << padRight(waiting[i].officerId, 4)
            << waiting[i].message << "\n";
    }
    for (int i = 0; i < (int)history.size(); i++)
    {
        out << "   #" << history[i].id << " " << padRight(history[i].type, 8)
            << padRight(history[i].status, 9) << "officer " << padRight(history[i].officerId, 4)
            << history[i].message << "\n";
    }
    out << "\n";

    // ----- 2. Blocked users -----
    out << "2. BLOCKED USERS\n";
    std::vector<User*> all = users.allUsers();
    int blockedCount = 0;
    for (int i = 0; i < (int)all.size(); i++)
    {
        if (all[i]->blocked)
        {
            out << "   " << padRight(all[i]->id, 4) << all[i]->name << " (" << all[i]->department
                << ")\n";
            blockedCount++;
        }
    }
    if (blockedCount == 0)
    {
        out << "   (none)\n";
    }
    out << "\n";

    // ----- 3. Investigations -----
    out << "3. LEAK INVESTIGATIONS\n";
    std::ifstream file(investigationsFile);
    int investigationCount = 0;
    std::string line;
    while (file && std::getline(file, line))
    {
        std::vector<std::string> parts = splitLine(line, '|');
        if (parts.size() < 6)
        {
            continue;
        }
        out << "   " << formatTime(toLongLong(parts[0])) << "  " << parts[1] << " found with "
            << parts[2] << "  ->  SOURCE: " << parts[3] << "\n";
        out << "      path: " << parts[4] << "\n";
        out << "      receivers: " << parts[5] << "\n";
        investigationCount++;
    }
    if (investigationCount == 0)
    {
        out << "   (none yet)\n";
    }
    out << "\n";

    // ----- 4. Department-wise risk -----
    out << "4. DEPARTMENT-WISE RISK (names sorted with bubble sort)\n";
    std::vector<std::string> departments = tree.departmentNames();
    bubbleSortNames(departments);
    out << "   " << padRight("Department", 18) << padRight("People", 7) << padRight("Total risk", 11)
        << "Average\n";
    for (int i = 0; i < (int)departments.size(); i++)
    {
        int people = tree.countEmployees(departments[i]);
        int total = departmentRisk(departments[i], now);
        int average = 0;
        if (people > 0)
        {
            average = total / people;
        }
        out << "   " << padRight(departments[i], 18) << padRight(std::to_string(people), 7)
            << padRight(std::to_string(total), 11) << average << "\n";
    }
    out << "\n";

    // ----- 5. Highest-risk users -----
    out << "5. HIGHEST-RISK USERS (merge sort)\n";
    std::vector<RiskEntry> ranking = monitor.sortByRisk(now);
    int shown = 0;
    for (int i = 0; i < (int)ranking.size() && shown < 5; i++)
    {
        if (ranking[i].score == 0)
        {
            break;
        }
        User* user = users.findUser(ranking[i].userId);
        std::string name = "";
        if (user != nullptr)
        {
            name = user->name;
        }
        out << "   " << (i + 1) << ". " << padRight(ranking[i].userId, 4) << padRight(name, 18)
            << "risk " << ranking[i].score << "\n";
        shown++;
    }
    if (shown == 0)
    {
        out << "   (no risky users)\n";
    }

    return out.str();
}

bool ReportGenerator::saveReport(const std::string& text, const std::string& fileName)
{
    std::ofstream file(fileName);
    if (!file)
    {
        return false;
    }
    file << text;
    return true;
}
