# Information Leak Detection and Security Officer Management System

CS-214 Data Structures & Algorithms semester project, GIKI.
This is a C++ console application. A Security Officer monitors access to sensitive documents, detects suspicious activity, raises alerts, and traces how a leaked document travelled from person to person until the leak source is found.

## Build and run

You need g++ (MinGW / MSYS2) on Windows. Open a terminal **in this folder** and run:

```
build.bat
```

This creates three programs:

| Program | What it is |
|---|---|
| `ilds.exe` | The system itself |
| `tests.exe` | 122 automatic tests of every data structure and feature |
| `benchmark.exe` | Timing experiments for the report (`--full` also runs the slow sorts on 100,000 records) |

Always start the programs from this folder, because they read the `seed` folder.
On the first run, the sample data in `seed/` is copied into a new `data/` folder. Every change is saved straight away into `data/`.
To start over, use **Admin → 18. Reset to sample data**, or delete the `data` folder.

## Sample logins

| Role | IDs | Password |
|---|---|---|
| Admin | A01 | admin123 |
| Security Officer | S01, S02, S03 | officer123 |
| Employee | E01 – E12 | emp123 |

## Demo for the viva (about 5 minutes)

The sample data contains a recorded leak. Document **D07 "Q4 Merger Plan"** (Top Secret, owner E05) went:
E05 → E01 (authorized) → E04 (unauthorized) → E11 (unauthorized) → EXTERNAL.

1. **Log in as S01.** Choose 1 (Process next alert) to see the EXTERNAL alert for D07. Then choose 5 (Trace leak source) and enter D07.
   The BFS path is printed in time order, DFS lists every receiver, and the **leak source is E01, not the owner E05**, because E01 made the first unauthorized transfer.
2. **Log in as E11** (risk 43). Try to view D07 twice (option 2). Access is denied and recorded, and the risk score goes 43 → 48 → 53.
3. **Log in as S02.** A RISK alert is waiting, and round robin assigned it to S02. Process it to see how the score was calculated. Block E11 (option 7) and show that E11 can no longer log in. Then undo (option 9).
4. **Log in as A01.** Show the department hierarchy, documents sorted by level, search by title (`q4`), and generate the report.

## Folder layout and ownership

Each member owns one folder. Each member should commit their own folder.

| Folder | Owner | Features |
|---|---|---|
| `src/Member1/` | Nawal Aamer | F1 Registration & Login, F2 Document Management |
| `src/Member2/` | Zarlish Nazzad | F3 Hierarchy & Access Control, F4 Employee Actions, F5 Activity Logging |
| `src/Member3/` | M. Ismail Ahmed | F6 Leak Detection & Alerts, F7 Leak Tracing, F8 Officer Actions & Reports |
| `src/common/`, `src/app/` | shared | Records (`Models.h`), helpers, menus |
| `seed/` | shared | Sample data files |
| `tests/`, `benchmark/` | shared | Tests and timing experiments |

## Where each DSA concept is used

| Concept | Where (file) |
|---|---|
| Array (`std::vector`) | All user IDs (`UserManager`), title-sorted array (`DocumentManager`), undo stack |
| Own array circular queue | Recent sensitive-access times per user (`Member3/CircularQueue`) |
| Singly linked list (`std::forward_list`) | Activity log with O(1) append through a saved "last" iterator (`Member2/ActivityLog`) |
| Doubly linked list (`std::list`) | Alert history browsed forward and backward; graph adjacency lists (`Member3/LeakMonitor`, `LeakTracingGraph`) |
| Own circular linked list | Round-robin officer rotation (`Member3/OfficerRing`) |
| Stack on array | Officer undo: `std::stack<OfficerAction, std::vector<...>>` (`Member3/OfficerActions`) |
| Stack on linked list | Rebuilding the traced leak path: `std::stack<Transfer, std::list<...>>` (`Member3/LeakTracingGraph`) |
| Queue on linked list | Waiting alerts, and the BFS frontier: `std::queue<..., std::list<...>>` |
| Recursion | BST insert/search/delete/traversal/height; department tree search/count/display; DFS; merge sort |
| Merge sort (own) | Documents by title or level; users by risk (`Member1/MergeSort`) |
| Insertion sort (own) | One user's log grouped by document (`Member2/SimpleSorts`) |
| Bubble sort (own) | Department names in the report (`Member2/SimpleSorts`) |
| Binary search (own) | Documents by title (`Member1/DocumentManager`) |
| Linear search | Users by name, log entries |
| Binary Search Tree (own) | Documents by ID, including the two-child delete case (`Member1/DocumentBST`) |
| General tree (own, first-child / next-sibling) | Organization → Department → Employee (`Member2/DepartmentTree`) |
| Directed graph + BFS/DFS (own) | Document transfers, leak tracing (`Member3/LeakTracingGraph`) |
| Hash map (`std::unordered_map`) | User ID → user, user ID → risk score, adjacency lists |
| File handling | `data/*.txt`: users, departments, documents, transfers, log, alerts, investigations, report |

## Time complexity

n = users or documents, L = log entries, V = graph nodes, E = transfers, k = path length.

| Operation | Structure | Average | Worst |
|---|---|---|---|
| Login / duplicate check | hash map | O(1) | O(n) |
| Search document by ID | BST | O(log n) | O(n) (sorted inserts) |
| Search by title | binary search | O(log n) | O(log n) |
| Add / delete document | BST + sorted array | O(n) | O(n) |
| Append to log | forward_list + saved iterator | O(1) | O(1) |
| Risk score of one user | scan of the log | O(L) | O(L) |
| Recent-access window | circular queue | O(1) | O(capacity) |
| Enqueue / process alert, next officer, undo | queue / circular list / stack | O(1) | O(1) |
| Sort documents / risk | merge sort | O(n log n) | O(n log n) |
| Sort small lists | insertion / bubble | O(n²) | O(n²), best O(n) |
| Hierarchy display / count | tree recursion | O(n) | O(n) |
| Trace path / find receivers | BFS / DFS | O(V + E) | O(V + E) |
| Delete a user | hash map + tree + graph | O(n + E) | O(n + E) |

Measured results are in `benchmark_results.txt`. Run `benchmark.exe` again to regenerate them.

## Decisions that differ slightly from the proposal

These are worth knowing for the viva.

1. **Password hash.** We use our own FNV-1a hash function instead of `std::hash`, because `std::hash` gives different numbers on different compilers, so a saved file would not load on another laptop.
2. **Sharing.** The system does not block a share to someone with low clearance or to EXTERNAL. That transfer is the leak we want to detect, so it is recorded and marked unauthorized. A user can share a document if their clearance allows it or if they received a copy. This is how a leak travels.
3. **Leak tracing.** BFS starts at the owner and follows only transfers of that document that happen **after** the sender received it. The parent links are then followed back from the holder and pushed onto a stack, so popping prints the path from owner to holder. If no chain starts at the owner, the search is repeated from everyone who was cleared for the document.
4. **Alerts.** A user only gets a new RISK alert if they have no open RISK alert and their score has gone up since the last one, so the queue is not flooded. An alert must be processed out of the queue before it can be resolved.
5. **Undo.** Each officer has their own undo stack. It is kept while the program runs and is not saved. Admin block/unblock has no undo, following the privileges table.
6. **Sample data.** There are 16 users: 1 admin, 3 officers and 12 employees. There are 5 departments (Engineering, with a "Cloud Team" sub-department to show recursion, plus Finance, Human Resources and Security Office), and 20 documents.
