// ReportGenerator.h - Member 3 (M. Ismail Ahmed)
// Feature 8: Reports.
//
// The report contains:
//   1. alerts (waiting and history)
//   2. blocked users
//   3. past leak investigations (read from the investigations file)
//   4. department-wise risk: the department tree is walked recursively to
//      add up the risk of every employee; department names are sorted with
//      bubble sort (small list)
//   5. the highest-risk users (merge sort)

#ifndef REPORT_GENERATOR_H
#define REPORT_GENERATOR_H

#include <string>

class UserManager;
class DepartmentTree;
class LeakMonitor;

class ReportGenerator
{
public:
    ReportGenerator(UserManager& users, DepartmentTree& tree, LeakMonitor& monitor);

    std::string generateReport(const std::string& investigationsFile);
    int departmentRisk(const std::string& department, long long now);
    bool saveReport(const std::string& text, const std::string& fileName);

private:
    UserManager& users;
    DepartmentTree& tree;
    LeakMonitor& monitor;
};

#endif
