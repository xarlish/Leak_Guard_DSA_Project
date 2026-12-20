// tests.cpp - automatic tests for every data structure and feature.
// Build with build.bat and run tests.exe from the project folder.
// Each check prints PASS or FAIL. At the end the number of failures is shown.

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "../src/Member1/DocumentBST.h"
#include "../src/Member1/DocumentManager.h"
#include "../src/Member1/MergeSort.h"
#include "../src/Member1/UserManager.h"
#include "AccessControl.h"
#include "ActivityLog.h"
#include "DepartmentTree.h"
#include "EmployeeActions.h"
#include "SimpleSorts.h"
#include "../ismail/CircularQueue.h"
#include "../ismail/LeakInvestigator.h"
#include "../ismail/LeakMonitor.h"
#include "../ismail/LeakTracingGraph.h"
#include "../ismail/OfficerActions.h"
#include "../ismail/OfficerRing.h"
#include "../ismail/ReportGenerator.h"
#include "../common/Utils.h"

int passed = 0;
int failed = 0;

void check(bool condition, const std::string& description)
{
    if (condition)
    {
        passed++;
        std::cout << "  PASS  " << description << "\n";
    }
    else
    {
        failed++;
        std::cout << "  FAIL  " << description << "   <-----\n";
    }
}

void section(const std::string& name)
{
    std::cout << "\n== " << name << " ==\n";
}

User makeUser(const std::string& id, Role role, Level clearance, const std::string& department)
{
    User u;
    u.id = id;
    u.name = "Person " + id;
    u.role = role;
    u.clearance = clearance;
    u.department = department;
    return u;
}

Document makeDocument(const std::string& id, const std::string& title, const std::string& owner,
                      Level level)
{
    Document d;
    d.id = id;
    d.title = title;
    d.ownerId = owner;
    d.level = level;
    return d;
}

std::string pathText(const std::vector<Transfer>& path)
{
    if (path.empty())
    {
        return "(empty)";
    }
    std::string text = path[0].from;
    for (int i = 0; i < (int)path.size(); i++)
    {
        text = text + ">" + path[i].to;
    }
    return text;
}

// ---------------------------------------------------------------------------
void testUserManager()
{
    section("Feature 1: UserManager (hash map)");
    UserManager users;
    std::string error;

    check(users.registerUser(makeUser("e01", Role::Employee, Level::Internal, "HR"), "pw", error),
          "register a user (ID is turned into upper case)");
    check(users.findUser("E01") != nullptr, "find the user by ID");
    check(!users.registerUser(makeUser("E01", Role::Employee, Level::Public, "HR"), "x", error),
          "duplicate ID is rejected");
    check(!users.registerUser(makeUser("EXTERNAL", Role::Employee, Level::Public, "HR"), "x", error),
          "reserved ID EXTERNAL is rejected");
    check(!users.registerUser(makeUser("A B", Role::Employee, Level::Public, "HR"), "x", error),
          "ID with a space is rejected");
    check(users.findUser("E01")->passwordHash == UserManager::hashPassword("pw"),
          "password is stored as a hash");
    check(UserManager::hashPassword("pw") != UserManager::hashPassword("pW"),
          "different passwords give different hashes");

    std::string reason;
    check(users.login("e01", "pw", reason) != nullptr, "login with the right password");
    check(users.login("E01", "wrong", reason) == nullptr, "login with a wrong password fails");
    users.findUser("E01")->blocked = true;
    check(users.login("E01", "pw", reason) == nullptr, "a blocked user cannot log in");

    users.registerUser(makeUser("E02", Role::Employee, Level::Public, "HR"), "pw", error);
    users.findUser("E02")->name = "Sara Iqbal";
    check(users.searchByName("iqb").size() == 1, "linear search by part of the name");

    std::filesystem::create_directory("tests_tmp");
    users.saveUsers("tests_tmp/users.txt");
    UserManager loaded;
    loaded.loadUsers("tests_tmp/users.txt");
    check(loaded.count() == 2 && loaded.findUser("E01")->blocked, "save and load users");

    check(users.deleteUser("E01") && users.findUser("E01") == nullptr && users.count() == 1,
          "delete a user");
}

// ---------------------------------------------------------------------------
void testBST()
{
    section("Feature 2: DocumentBST");
    DocumentBST tree;
    std::string ids[7] = {"D04", "D02", "D06", "D01", "D03", "D05", "D07"};
    for (int i = 0; i < 7; i++)
    {
        tree.insert(makeDocument(ids[i], "T" + ids[i], "E01", Level::Public));
    }
    check(tree.size() == 7, "insert 7 documents");
    check(tree.height() == 3, "balanced insert order gives height 3");
    check(!tree.insert(makeDocument("D03", "x", "E01", Level::Public)), "duplicate ID rejected");
    check(tree.search("D05") != nullptr && tree.search("D05")->title == "TD05", "search finds D05");
    check(tree.search("D99") == nullptr, "search for a missing ID returns nullptr");

    std::vector<Document*> inOrder = tree.inOrder();
    bool sorted = true;
    for (int i = 1; i < (int)inOrder.size(); i++)
    {
        if (inOrder[i - 1]->id > inOrder[i]->id)
        {
            sorted = false;
        }
    }
    check(sorted, "in-order traversal is sorted by ID");

    check(tree.remove("D01") && tree.search("D01") == nullptr, "remove a leaf");
    check(tree.remove("D02") && tree.search("D02") == nullptr && tree.search("D03") != nullptr,
          "remove a node with one child");
    check(tree.remove("D06") && tree.search("D06") == nullptr && tree.search("D05") != nullptr &&
              tree.search("D07") != nullptr,
          "remove a node with two children");
    check(tree.remove("D04") && tree.search("D04") == nullptr && tree.size() == 3,
          "remove the root (two children)");
    check(!tree.remove("D04"), "removing a missing ID returns false");

    DocumentBST chain;
    for (int i = 1; i <= 50; i++)
    {
        std::string id = "D" + std::to_string(100 + i);
        chain.insert(makeDocument(id, "x", "E01", Level::Public));
    }
    check(chain.height() == 50, "IDs inserted in sorted order make a chain (worst case)");
}

// ---------------------------------------------------------------------------
void testDocumentManager()
{
    section("Feature 2: DocumentManager (binary search, merge sort)");
    DocumentManager docs;
    std::string error;
    docs.addDocument(makeDocument("D03", "Payroll Records", "E01", Level::Confidential), error);
    docs.addDocument(makeDocument("D01", "Annual Report", "E01", Level::Internal), error);
    docs.addDocument(makeDocument("D02", "Payment Policy", "E01", Level::TopSecret), error);
    docs.addDocument(makeDocument("D04", "Zebra Notes", "E01", Level::Public), error);

    check(docs.searchByTitle("pay").size() == 2, "binary search by title prefix 'pay' finds 2");
    check(docs.searchByTitle("PAYROLL RECORDS").size() == 1, "exact title search ignores capitals");
    check(docs.searchByTitle("xyz").empty(), "title search with no match");

    std::vector<Document*> byTitle = docs.sortDocuments(DocSortKey::Title);
    check(byTitle[0]->id == "D01" && byTitle[3]->id == "D04", "merge sort by title");
    std::vector<Document*> byLevel = docs.sortDocuments(DocSortKey::Level);
    check(byLevel[0]->id == "D02" && byLevel[3]->id == "D04", "merge sort by level (Top Secret first)");

    check(docs.nextDocumentId() == "D05", "next document ID is D05");
    check(docs.deleteDocument("D02") && docs.searchByTitle("pay").size() == 1,
          "delete removes from BST and title array");

    // Load 200 documents saved in ID order: the shuffle should keep the BST short.
    DocumentManager many;
    for (int i = 1; i <= 200; i++)
    {
        many.addDocument(makeDocument("D" + std::to_string(1000 + i), "Doc " + std::to_string(i), "E01",
                                      Level::Public),
                         error);
    }
    many.saveDocuments("tests_tmp/docs.txt");
    DocumentManager loaded;
    loaded.loadDocuments("tests_tmp/docs.txt");
    check(loaded.count() == 200, "save and load 200 documents");
    check(loaded.treeHeight() < 30,
          "shuffled loading keeps the BST short (height " + std::to_string(loaded.treeHeight()) +
              " instead of 200)");
}

// ---------------------------------------------------------------------------
void testSorts()
{
    section("Sorting: merge, insertion, bubble");
    std::vector<RiskEntry> risks;
    int scores[6] = {10, 50, 0, 50, 33, 7};
    std::string ids[6] = {"E1", "E2", "E3", "E0", "E4", "E5"};
    for (int i = 0; i < 6; i++)
    {
        RiskEntry r;
        r.userId = ids[i];
        r.score = scores[i];
        risks.push_back(r);
    }
    mergeSortRisk(risks);
    check(risks[0].userId == "E0" && risks[1].userId == "E2" && risks[2].score == 33 &&
              risks[5].score == 0,
          "merge sort risk: highest first, ties by ID");

    std::vector<LogEntry> entries;
    std::string docs[5] = {"D3", "D1", "D3", "D2", "D1"};
    for (int i = 0; i < 5; i++)
    {
        LogEntry e;
        e.docId = docs[i];
        e.time = i;
        entries.push_back(e);
    }
    insertionSortByDocument(entries);
    check(entries[0].docId == "D1" && entries[0].time == 1 && entries[1].time == 4 &&
              entries[4].docId == "D3" && entries[4].time == 2,
          "insertion sort groups by document and keeps time order (stable)");

    std::vector<std::string> names;
    names.push_back("Security Office");
    names.push_back("engineering");
    names.push_back("Finance");
    names.push_back("Cloud Team");
    bubbleSortNames(names);
    check(names[0] == "Cloud Team" && names[1] == "engineering" && names[3] == "Security Office",
          "bubble sort names A to Z ignoring capitals");
}

// ---------------------------------------------------------------------------
void testCircularQueue()
{
    section("Feature 6: CircularQueue (array)");
    CircularQueue q;
    check(q.isEmpty() && q.dequeue() == -1, "new queue is empty");
    for (int i = 1; i <= QUEUE_CAPACITY; i++)
    {
        q.enqueue(i);
    }
    check(q.isFull() && q.peek() == 1, "queue fills up to capacity");
    q.enqueue(100);
    check(q.size() == QUEUE_CAPACITY && q.peek() == 2, "when full, the oldest time is dropped");
    q.removeOlderThan(10);
    check(q.peek() == 10 && q.size() == QUEUE_CAPACITY - 8, "remove times older than 10");
    for (int i = 0; i < 40; i++)
    {
        q.enqueue(1000 + i);   // wraps around the array several times
    }
    check(q.peek() == 1000 + 40 - QUEUE_CAPACITY, "wrap-around keeps the newest times in order");
}

// ---------------------------------------------------------------------------
void testOfficerRing()
{
    section("Feature 6: OfficerRing (circular linked list)");
    OfficerRing ring;
    check(ring.nextOfficer() == "-", "empty ring has no officer");
    ring.addOfficer("S01");
    ring.addOfficer("S02");
    ring.addOfficer("S03");
    std::string order = ring.nextOfficer();
    order = order + ring.nextOfficer();
    order = order + ring.nextOfficer();
    order = order + ring.nextOfficer();
    check(order == "S01S02S03S01", "round robin goes around the circle");
    ring.removeOfficer("S01");   // S01 was the current one
    check(ring.nextOfficer() == "S02", "removing the current officer continues with the next one");
    ring.setCurrent("S03");
    check(ring.nextOfficer() == "S02" && ring.allOfficers().size() == 2, "setCurrent and size after remove");
}

// ---------------------------------------------------------------------------
void testDepartmentTree()
{
    section("Feature 3: DepartmentTree (general tree)");
    DepartmentTree tree;
    check(tree.addDepartment("Engineering", ORG_ROOT), "add a department");
    check(tree.addDepartment("Cloud Team", "engineering"), "add a sub-department (name ignores capitals)");
    check(!tree.addDepartment("Cloud Team", ORG_ROOT), "duplicate department rejected");
    check(!tree.addDepartment("X", "Nowhere"), "missing parent rejected");
    tree.addDepartment("Finance", ORG_ROOT);

    tree.assignToDepartment("E01", "Engineering");
    tree.assignToDepartment("E02", "Cloud Team");
    tree.assignToDepartment("E03", "Finance");
    check(tree.countEmployees("Engineering") == 2, "count includes sub-departments (recursion)");
    check(tree.countEmployees(ORG_ROOT) == 3, "count for the whole organization");
    tree.assignToDepartment("E03", "Cloud Team");
    check(tree.countEmployees("Finance") == 0 && tree.countEmployees("Cloud Team") == 2,
          "moving an employee to another department");
    check(tree.employeesUnder("Engineering").size() == 3, "collect employees recursively");
    check(tree.removeEmployee("E02") && tree.countEmployees(ORG_ROOT) == 2, "remove an employee");
    check(tree.departmentNames().size() == 3, "list department names");

    tree.saveDepartments("tests_tmp/departments.txt");
    DepartmentTree loaded;
    loaded.loadDepartments("tests_tmp/departments.txt");
    check(loaded.findDepartmentName("cloud team") == "Cloud Team", "save and load departments");
}

// ---------------------------------------------------------------------------
void testAccessAndLog()
{
    section("Feature 3 + 5: AccessControl and ActivityLog (linked list)");
    User internal = makeUser("E1", Role::Employee, Level::Internal, "HR");
    Document confidential = makeDocument("D1", "x", "E9", Level::Confidential);
    Document internalDoc = makeDocument("D2", "y", "E9", Level::Internal);

    check(!AccessControl::checkAccess(internal, confidential), "Internal user cannot open Confidential");
    check(AccessControl::checkAccess(internal, internalDoc), "Internal user can open Internal");
    internal.blocked = true;
    check(!AccessControl::checkAccess(internal, internalDoc), "blocked user cannot open anything");
    check(AccessControl::isUnauthorizedTransfer(nullptr, internalDoc), "sending to EXTERNAL is unauthorized");

    ActivityLog log;
    std::string docs[4] = {"D2", "D1", "D2", "D1"};
    for (int i = 0; i < 4; i++)
    {
        LogEntry e;
        e.time = 100 + i;
        e.userId = "E1";
        e.docId = docs[i];
        e.action = ACTION_VIEW;
        log.logActivity(e);
    }
    LogEntry other;
    other.userId = "E2";
    other.docId = "D1";
    other.action = ACTION_COPY;
    log.logActivity(other);

    std::vector<LogEntry> all = log.allEntries();
    check(log.count() == 5 && all[0].time == 100 && all[4].userId == "E2", "entries are kept in order");
    check(log.searchLog("E1").size() == 4, "search the log of one user");
    check(log.searchByDocument("D1").size() == 3, "search the log of one document");
    std::vector<LogEntry> grouped = log.sortUserLog("E1");
    check(grouped[0].docId == "D1" && grouped[0].time == 101 && grouped[3].docId == "D2",
          "user log grouped by document");

    log.saveLog("tests_tmp/log.txt");
    ActivityLog loaded;
    loaded.loadLog("tests_tmp/log.txt");
    LogEntry extra;
    extra.userId = "E3";
    loaded.logActivity(extra);
    std::vector<LogEntry> loadedAll = loaded.allEntries();
    check(loaded.count() == 6 && loadedAll[5].userId == "E3", "save, load, then append at the end");
}

// ---------------------------------------------------------------------------
void testGraph()
{
    section("Feature 7: LeakTracingGraph (BFS, DFS, time order)");
    LeakTracingGraph graph;
    Transfer t;
    t.docId = "D1";

    // Owner O shares with A at time 10, A with B at time 20, B with EXTERNAL at 30.
    // A also shares with C at time 5 - BEFORE A had the document.
    t.from = "O"; t.to = "A"; t.time = 10; t.unauthorized = false; graph.addTransfer(t);
    t.from = "A"; t.to = "B"; t.time = 20; t.unauthorized = true;  graph.addTransfer(t);
    t.from = "B"; t.to = "EXTERNAL"; t.time = 30; t.unauthorized = true; graph.addTransfer(t);
    t.from = "A"; t.to = "C"; t.time = 5; t.unauthorized = false; graph.addTransfer(t);
    // A transfer of a different document must be ignored.
    t.docId = "D2"; t.from = "O"; t.to = "Z"; t.time = 1; graph.addTransfer(t);

    std::vector<std::string> start;
    start.push_back("O");
    std::vector<Transfer> path = graph.tracePath("D1", start, "EXTERNAL");
    check(pathText(path) == "O>A>B>EXTERNAL", "BFS finds the path owner -> holder in order");
    check(graph.findSource(path) == "A", "leak source = sender of the first unauthorized transfer");
    check(graph.tracePath("D1", start, "C").empty(),
          "time order: A->C happened before A had the document, so no path to C");
    check(graph.tracePath("D1", start, "Z").empty(), "other documents' transfers are ignored");

    std::vector<std::string> receivers = graph.findReceivers("D1", "O");
    check(receivers.size() == 4, "DFS finds every receiver of the document");

    check(graph.hasReceived("B", "D1") && !graph.hasReceived("O", "D1"), "hasReceived");

    graph.removeUser("B");
    check(graph.tracePath("D1", start, "EXTERNAL").empty() && graph.transferCount() == 3,
          "removing a user removes his/her transfers");
}

// ---------------------------------------------------------------------------
// Uses the real sample data in the seed folder.
void testSeedScenario()
{
    section("Sample data: the recorded D07 leak");
    UserManager users;
    DocumentManager docs;
    ActivityLog log;
    LeakTracingGraph graph;
    LeakMonitor monitor(log, users);
    LeakInvestigator investigator(docs, users, graph, log);

    check(users.loadUsers("seed/users.txt") && users.count() == 16, "load 16 sample users");
    check(docs.loadDocuments("seed/documents.txt") && docs.count() == 20, "load 20 sample documents");
    check(graph.loadTransfers("seed/transfers.txt") && graph.transferCount() == 9, "load 9 transfers");
    check(log.loadLog("seed/log.txt") && log.count() == 24, "load 24 log entries");
    monitor.rebuildOfficers();
    check(monitor.loadAlerts("seed/alerts.txt") && monitor.pendingCount() == 1, "load 1 waiting alert");

    std::string reason;
    check(users.login("A01", "admin123", reason) != nullptr, "admin can log in with admin123");
    check(users.login("S01", "officer123", reason) != nullptr, "officer can log in with officer123");
    check(users.login("E11", "emp123", reason) != nullptr, "employee can log in with emp123");

    long long now = currentTime();
    check(monitor.calculateRisk("E11", now) == 43, "risk of E11 = 8 + 20 + 3x5 = 43");
    check(monitor.calculateRisk("E01", now) == 32, "risk of E01 = 8 + 20 + 4 = 32");
    check(monitor.calculateRisk("E02", now) == 26, "risk of E02 = 3 + 3 + 20 = 26");

    Investigation result = investigator.investigate("D07");
    check(result.ok, "D07 can be investigated");
    check(pathText(result.path) == "E05>E01>E04>E11>EXTERNAL", "path E05 > E01 > E04 > E11 > EXTERNAL");
    check(result.sourceId == "E01", "leak source is E01 (not the owner E05)");
    check(result.receivers.size() == 4, "4 receivers of D07");

    Investigation notLeaked = investigator.investigate("D05");
    check(!notLeaked.ok, "a document that is not leaked cannot be investigated");
}

// ---------------------------------------------------------------------------
// Employee actions, alerts and officer actions working together.
void testEndToEnd()
{
    section("Features 4, 6, 8: actions, alerts, officers, undo, report");
    UserManager users;
    DocumentManager docs;
    DepartmentTree tree;
    ActivityLog log;
    LeakTracingGraph graph;
    LeakMonitor monitor(log, users);
    LeakInvestigator investigator(docs, users, graph, log);
    EmployeeActions employee(users, docs, log, graph, monitor, investigator);
    OfficerActions officer(users, monitor, log);
    ReportGenerator reports(users, tree, monitor);

    std::string error;
    users.registerUser(makeUser("A01", Role::Admin, Level::TopSecret, "Sec"), "a", error);
    users.registerUser(makeUser("S01", Role::SecurityOfficer, Level::TopSecret, "Sec"), "s", error);
    users.registerUser(makeUser("S02", Role::SecurityOfficer, Level::TopSecret, "Sec"), "s", error);
    users.registerUser(makeUser("E01", Role::Employee, Level::TopSecret, "Eng"), "e", error);
    users.registerUser(makeUser("E02", Role::Employee, Level::Public, "Eng"), "e", error);
    users.registerUser(makeUser("E03", Role::Employee, Level::Public, "Fin"), "e", error);
    tree.buildHierarchy(users);
    monitor.rebuildOfficers();
    docs.addDocument(makeDocument("D01", "Secret Plan", "E01", Level::TopSecret), error);
    docs.addDocument(makeDocument("D02", "Menu", "E02", Level::Public), error);

    User& e01 = *users.findUser("E01");
    User& e02 = *users.findUser("E02");
    User& e03 = *users.findUser("E03");
    User& s01 = *users.findUser("S01");
    User& a01 = *users.findUser("A01");

    check(employee.listMyDocuments(e02).size() == 1, "E02 (Public) sees only 1 document");
    check(!employee.viewDocument(e02, "D01").ok, "E02 cannot view a Top Secret document");
    check(log.searchLog("E02")[0].action == ACTION_DENIED, "the denied attempt is logged");
    check(employee.downloadDocument(e01, "D01").ok, "E01 (Top Secret) can download it");

    check(!employee.shareDocument(e02, "D01", "E03").ok, "E02 cannot share a document he does not have");
    ActionResult share = employee.shareDocument(e01, "D01", "E02");
    check(share.ok && graph.transfersOfDocument("D01")[0].unauthorized,
          "E01 -> E02 is allowed but marked UNAUTHORIZED");
    check(employee.listReceivedAboveClearance(e02).size() == 1, "E02 now holds a document above clearance");
    check(employee.shareDocument(e02, "D01", "E03").ok, "E02 can forward the copy he received");

    int alertsBefore = monitor.pendingCount();
    check(employee.shareDocument(e03, "D01", "EXTERNAL").ok, "E03 sends it to EXTERNAL");
    check(docs.searchDocument("D01")->leaked && docs.searchDocument("D01")->foundHolder == EXTERNAL_ID,
          "reaching EXTERNAL marks the document as leaked automatically");
    check(monitor.pendingCount() > alertsBefore, "an EXTERNAL alert is raised");

    Investigation result = investigator.investigate("D01");
    check(pathText(result.path) == "E01>E02>E03>EXTERNAL" && result.sourceId == "E01",
          "investigation finds the path and source E01");

    // E02 tries to open the document again and again until the score passes 50.
    // E02 so far: 2 denied (view + the share before he had it) = 10,
    //             1 Top Secret share = 8, 1 unauthorized transfer = 20.  Total 38.
    int risk = monitor.calculateRisk("E02", currentTime());
    check(risk == 38, "E02 risk is 38 before the extra attempts");
    int pending = monitor.pendingCount();
    employee.viewDocument(e02, "D01");   // 43
    employee.viewDocument(e02, "D01");   // 48
    check(monitor.pendingCount() == pending, "no RISK alert below 50 (score 48)");
    employee.viewDocument(e02, "D01");   // 53
    check(monitor.pendingCount() == pending + 1, "one RISK alert when the score reaches 50 (score 53)");
    employee.viewDocument(e02, "D01");
    employee.viewDocument(e02, "D01");
    check(monitor.pendingCount() == pending + 1, "no second alert while the first is still open");

    // Alerts come out of the queue in arrival order and go to officers in turn.
    std::vector<Alert> waiting = monitor.pendingAlerts();
    check(waiting.size() == 2 && waiting[0].officerId == "S01" && waiting[1].officerId == "S02",
          "alerts are given to S01, then S02 (round robin)");
    Alert first;
    Alert second;
    monitor.processAlert(first);
    monitor.processAlert(second);
    check(first.type == "EXTERNAL" && second.type == "RISK", "queue is first in, first out");
    check(monitor.currentAlert()->id == second.id && monitor.previousAlert() &&
              monitor.currentAlert()->id == first.id && !monitor.previousAlert() && monitor.nextAlert(),
          "history can be browsed backwards and forwards");

    // Officer actions and undo.
    check(officer.blockUser(s01, "E02").ok && e02.blocked, "officer blocks E02");
    std::string reason;
    check(users.login("E02", "e", reason) == nullptr, "blocked E02 cannot log in");
    check(officer.resolveAlert(s01, second.id).ok && monitor.findAlert(second.id)->status == "RESOLVED",
          "officer resolves the RISK alert");
    check(officer.undoAction(s01).ok && monitor.findAlert(second.id)->status == "PROCESSED",
          "undo puts the alert back to PROCESSED");
    check(officer.undoAction(s01).ok && !e02.blocked, "second undo unblocks E02");
    check(!officer.undoAction(s01).ok, "nothing left to undo");
    check(!officer.blockUser(s01, "A01").ok, "an officer cannot block the admin");
    check(!officer.blockUser(s01, "S01").ok, "an officer cannot block himself");
    check(officer.blockUser(a01, "E03").ok && officer.undoCount("A01") == 0,
          "admin can block, but admin actions are not on an undo stack");

    // Blocking an officer takes him out of the round robin.
    officer.blockUser(a01, "S02");
    check(monitor.officerOrder().size() == 1, "blocked officer gets no new alerts");

    // Burst: more than 5 sensitive accesses in 10 minutes adds 15.
    int before = monitor.calculateRisk("E01", currentTime());
    for (int i = 0; i < 6; i++)
    {
        employee.viewDocument(e01, "D01");
    }
    RiskDetails details = monitor.riskDetails("E01", currentTime());
    check(details.burst && details.score == before + WEIGHT_BURST, "burst of 6 sensitive views adds 15");

    // Report.
    std::string report = reports.generateReport("tests_tmp/no_investigations.txt");
    check(report.find("DEPARTMENT-WISE RISK") != std::string::npos &&
              report.find("E03") != std::string::npos,
          "report has the department section and lists blocked user E03");
    int engineering = reports.departmentRisk("Eng", currentTime());
    int sum = monitor.calculateRisk("E01", currentTime()) + monitor.calculateRisk("E02", currentTime());
    check(engineering == sum, "department risk = sum of its employees' risk");

    // Alerts file round trip.
    monitor.saveAlerts("tests_tmp/alerts.txt");
    LeakMonitor loaded(log, users);
    loaded.rebuildOfficers();
    loaded.loadAlerts("tests_tmp/alerts.txt");
    check(loaded.alertHistory().size() == 2 && loaded.pendingCount() == 0, "save and load alerts");
}

int main()
{
    std::cout << "Running tests (run this from the project folder)...\n";
    testUserManager();
    testBST();
    testDocumentManager();
    testSorts();
    testCircularQueue();
    testOfficerRing();
    testDepartmentTree();
    testAccessAndLog();
    testGraph();
    testSeedScenario();
    testEndToEnd();

    std::filesystem::remove_all("tests_tmp");

    std::cout << "\n==================================\n";
    std::cout << "  " << passed << " passed, " << failed << " failed\n";
    std::cout << "==================================\n";
    if (failed > 0)
    {
        return 1;
    }
    return 0;
}
