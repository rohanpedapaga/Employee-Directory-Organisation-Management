# Employee Directory & Organisation Hierarchy Management System

**Group 7 — C++17 Advanced Data Structures (DSA) Mini Project**

A modular, menu-driven **C++17** command-line backend application that manages employee records, department groupings, salary analytics, and multi-level reporting hierarchies using **four manually implemented data structures** synchronized with **SQLite** for permanent storage.

---

## 1. Project Title

**Employee Directory & Organisation Hierarchy Management System**
- **Group:** Group 7
- **Language Standard:** C++17
- **Database:** SQLite3 (Official C API Amalgamation)
- **Domain:** Advanced Data Structures & Algorithms (DSA) Mini Project

---

## 2. Project Overview

The **Employee Directory & Organisation Hierarchy Management System** manages employee profiles (`employeeId`, `name`, `department`, `designation`, `salary`, `managerId`), department-wise records, salary analytics, and manager-subordinate hierarchies.

Instead of relying solely on SQL queries for every lookup, sort, or tree traversal, the application loads records from SQLite into **four custom, manually coded in-memory data structures**—a **Hash Table**, an **Organisation Binary Tree (LCRS)**, two **AVL Trees**, and **Department-Wise Singly Linked Lists**—so each operation runs on the data structure best suited for it while SQLite remains the permanent source of truth on disk.

---

## 3. Problem Statement

A basic flat-file or simple database-only CRUD script struggles when an organisation needs:
- Instant $O(1)$ employee lookups by ID.
- Maintaining employee lists sorted simultaneously by ID and by Name without re-sorting on every request.
- Representing arbitrary-width reporting trees (where one manager oversees many direct reports), tracing upward manager chains, and rejecting circular reporting loops.
- Grouping and transferring employees across departments with fast per-department headcount and salary aggregation.

Using dedicated in-memory data structures alongside SQLite solves all four problems cleanly while preserving ACID persistence across application restarts.

---

## 4. Project Objectives

- Implement complete **Employee CRUD** operations (Add, Update, Delete, View) with strict input validation.
- Provide **$O(1)$ average-case Employee ID lookup** using a custom Hash Table.
- Support **name-based searching** and **sorted directory views** (by ID and by Name) using self-balancing AVL Trees.
- Model and traverse **organisation hierarchies** (direct reports, all descendants, manager chains, safe manager deletion, and cycle detection) using a Left-Child Right-Sibling (LCRS) Binary Tree.
- Manage **department-wise employee lists** and transfers using Singly Linked Lists.
- Compute **salary analytics** (highest-paid overall, highest-paid per department, department average and total expenditure).
- Persist all state permanently in **SQLite** (`data/employees.db`) with foreign key constraints and transactions.

---

## 5. Features

- **Employee Management:** Add, update, delete, and display employee details.
- **Employee Search:** Search by Employee ID (`HashTable`), by Employee Name (`AVLTree`), and by Department (`DepartmentDirectory`).
- **Sorted Employee Directory:** Display all employees sorted by ID (`AVLKeyMode::BY_ID`) or alphabetically by Name (`AVLKeyMode::BY_NAME`).
- **Organisation Hierarchy:** Assign or change managers, display the full Unicode tree (`├──`, `└──`, `│`), list direct reports, list all descendants, and trace upward manager chains.
- **Safe Manager Deletion & Cycle Prevention:** Blocks circular reporting relationships and refuses to delete a manager with direct reports unless a valid replacement manager ID is provided.
- **Department Management:** Display department-wise employee lists, transfer employees between departments on update, and query department headcounts.
- **Salary & Department Analytics:** Identify the highest-paid employee overall, highest-paid employee in each department, average department salary, and total department salary expenditure.
- **SQLite Persistence:** Automatically initializes `data/employees.db`, executes all writes inside SQLite transactions, and restores all four DSA structures on startup.
- **Strict Input Validation (Mandatory Double Quotes for Alphabetic Inputs):**
  All alphabetic CLI inputs (**Name**, **Department**, **Designation**) must be enclosed in double quotation marks during input, e.g.:
  ```text
  "Rohan"
  "Engineering"
  "Software Developer"
  ```
  The quotation marks are validated and stripped by `parseQuotedName()`, `parseQuotedDepartment()`, and `parseQuotedDesignation()` before storing the clean text (e.g., `Rohan`, `Engineering`, `Software Developer`) in SQLite and the in-memory data structures.

---

## 6. Technologies Used

| Technology | Purpose in This Project |
| :--- | :--- |
| **C++17** | Core application, DSA implementations, `std::optional`, `std::filesystem`, and CLI logic. |
| **SQLite3 (3.55.0)** | Embedded relational database (`data/employees.db`) for permanent ACID storage. |
| **SQLite C API** | Official `sqlite3.c` / `sqlite3.h` amalgamation used via `sqlite3_prepare_v2`, `sqlite3_bind_*`, and `sqlite3_step`. |
| **GCC / G++ (MSYS2 UCRT64)** | Direct C++17 compilation (`g++ -std=c++17 -Wall -Wextra`) without CMake or Make. |
| **PowerShell** | Terminal environment on Windows for building, running the CLI, and executing test suites. |
| **Antigravity IDE** | Development environment used to author, build, and test the codebase. |
| **Git & GitHub** | Version control and source code hosting. |

---

## 7. Data Structures Implemented

All four data structures are implemented **manually** using raw pointers and `new`/`delete`—no STL associative or list containers (`std::map`, `std::unordered_map`, `std::set`, `std::list`) are used.

### A. Hash Table (`HashTable`)
- **Hashing:** Uses the **FNV-1a 64-bit hash function** (`computeHash()`) over `employeeId`, modulo `capacity_`.
- **Buckets & Separate Chaining:** Maintains a dynamically allocated array `HashNode** buckets_` (`INITIAL_CAPACITY = 10`). Collisions are resolved by chaining `HashNode`s (`Employee data`, `HashNode* next`) in the same bucket.
- **Dynamic Resizing:** When `(size_ + 1) / capacity_ > 0.75` (`MAX_LOAD_FACTOR`), `rehash()` doubles `capacity_` and re-links existing `HashNode`s into the new buckets.
- **Operations:** `insert()`, `search()`, `update()`, `remove()` (handling head, middle, and tail nodes in a bucket), and `display()`.
- **Example:** `search("E003")` hashes `"E003"` to its bucket index and walks only that bucket's short chain for $O(1)$ average lookup.

### B. Organisation Binary Tree (`OrgBinaryTree`)
- **Representation:** **Left-Child Right-Sibling (LCRS)** Binary Tree. Each `OrgNode` stores:
  - `firstChild`: points to the manager's first direct report.
  - `nextSibling`: points to the next peer reporting to the same manager.
  - `parent`: points upward to the immediate manager (`nullptr` for top-level roots).
- **Capabilities:** Supports any number of direct reports per manager while remaining a binary tree structure. Powers recursive hierarchy printing (`displayChildrenTree()`), `displayDirectReports()`, `displayAllDescendants()`, `displayManagerChain()`, cycle detection (`isDescendant()`), and safe manager deletion (`removeEmployee()`).
- **Example Hierarchy:**
  ```text
  E001 Rohan (CEO)
  │
  ├── E002 Shalini (Technical Manager)
  │   ├── E003 Sathya (Software Developer)
  │   └── E005 Arjun (Senior Developer)
  └── E004 Puneeth (HR Executive)
  ```

### C. AVL Tree (`AVLTree`)
- **BST & Self-Balancing:** Each `AVLNode` stores `Employee data`, `AVLNode* left`, `AVLNode* right`, and `int height`. `getBalanceFactor()` maintains `height(left) - height(right)` within `{-1, 0, +1}`.
- **Rotations:** `rebalance()` performs manual **LL** (`rotateRight()`), **RR** (`rotateLeft()`), **LR** (`rotateLeftRight()`), and **RL** (`rotateRightLeft()`) rotations on insertion and deletion.
- **Two Independent Instances:**
  1. `idTree_` (`AVLKeyMode::BY_ID`): ordered by `employeeId`.
  2. `nameTree_` (`AVLKeyMode::BY_NAME`): ordered alphabetically by `name`, using `employeeId` as a secondary tie-breaker for identical names.
- **Sorted Directory:** `inorder()` traverses Left → Node → Right to print sorted employee listings in $O(n)$ time.

### D. Singly Linked List (`SinglyLinkedList` & `DepartmentDirectory`)
- **Node Structure:** `ListNode` holds `Employee data` and `ListNode* next`.
- **Department Grouping:** `DepartmentDirectory` maintains a singly linked list of `DepartmentNode`s, where each department owns its own `SinglyLinkedList` of employees.
- **Operations:** `insert()`, `searchById()`, `removeById()` (head, middle, tail), `transferEmployee()` (moves a node between department lists when an employee's department changes), `countInDepartment()`, and department salary analytics.

---

## 8. C++ Programming Concepts Used

Every concept below is directly present in the repository's source files:

1. **Object-Oriented Programming, Classes & Objects:** Core components are modeled as classes (`HashTable`, `OrgBinaryTree`, `AVLTree`, `SinglyLinkedList`, `DepartmentDirectory`, `DatabaseManager`, `DirectoryService`, `CLIHandler`) instantiated in `src/main.cpp` and `DirectoryService`.
2. **Encapsulation & Access Specifiers:** Internal node pointers and database handles (`buckets_`, `root_`, `head_`, `db_`) are `private`, exposed only through `public` methods.
3. **Abstraction:** `DirectoryService` hides SQLite prepared statements and multi-structure synchronization behind high-level methods like `addEmployee()` and `assignManager()`.
4. **Constructors & Destructors:** Every DSA class initializes empty state in its constructor and frees all heap-allocated nodes in its destructor (`~HashTable()`, `~OrgBinaryTree()`, `~AVLTree()`, `~SinglyLinkedList()`, `~DepartmentDirectory()`).
5. **Pointers & Dynamic Memory Allocation (`new` / `delete`):** Nodes and bucket arrays are allocated manually:
   ```cpp
   // src/ds/HashTable.cpp
   buckets_ = new HashNode*[capacity_]();
   HashNode* newNode = new HashNode(employee, buckets_[index]);
   ```
6. **Linked Structures:** `HashNode* next`, `ListNode* next`, `DepartmentNode* next`, and `OrgNode` (`firstChild`, `nextSibling`, `parent`).
7. **Recursion:** Used across tree traversals, search, insertion, deletion, height/balance checks, and subtree destruction (`AVLTree::insertNode()`, `AVLTree::removeNode()`, `OrgBinaryTree::findNode()`, `OrgBinaryTree::displayChildrenTree()`, `DirectoryService::findHighestPaidInAVL()`).
8. **Function Overloading:** `AVLTree::searchById()`, `HashTable::search()`, `OrgBinaryTree::insertEmployee(const Employee&)` vs `insertEmployee(id, name, managerId, designation)`, and `printEmployee(const Employee&)` vs `printEmployee(const Employee&, std::ostream&)`.
9. **Const Correctness:** Read-only queries and getters are marked `const` (`search() const`, `displayHierarchy() const`, `getHighestPaidEmployee() const`, `getBalanceFactor(const AVLNode*) const`).
10. **Pass by Reference & Pass by Value:** Large structs/strings are passed by `const&` (`const Employee& employee`), output parameters use references (`double& outSalary`, `int& outChoice`), and small primitives (`double salary`, `int minChoice`) are passed by value.
11. **Header & Source Separation (Modular Programming):** Declarations live in `include/<module>/*.hpp` with `#ifndef` include guards, and implementations live in `src/<module>/*.cpp`.
12. **Exception Handling:** `parseMenuChoice()` in `src/models/Employee.cpp` uses `try { std::stoi(trimmed); } catch (const std::out_of_range&) { ... }` to reject integer overflow safely.
13. **RAII & Resource Management:** `DatabaseManager.cpp` defines an internal `PreparedStatement` RAII class whose destructor calls `sqlite3_finalize(stmt_)` automatically on every exit path; `DatabaseManager::~DatabaseManager()` calls `close()`.
14. **`std::optional` (C++17):** `Employee::managerId` (`std::optional<std::string>`) cleanly models SQL `NULL` vs. an assigned manager ID, and `DirectoryService::getHighestPaidEmployee()` returns `std::optional<Employee>`.
15. **Enumerations (`enum class`):** `enum class AVLKeyMode { BY_ID, BY_NAME };` in `include/ds/AVLTree.hpp` selects the sorting key mode cleanly.
16. **Prepared Statements & SQLite C API:** `DatabaseManager` uses `sqlite3_prepare_v2`, `sqlite3_bind_text`, `sqlite3_bind_double`, `sqlite3_bind_null`, `sqlite3_step`, and `sqlite3_column_*`.
17. **Transaction Management:** `DirectoryService` wraps multi-step SQLite writes in `db_.beginTransaction()`, `db_.commitTransaction()`, and `db_.rollbackTransaction()`.
18. **Input Validation:** Centralized in `Employee.hpp` / `Employee.cpp` (`validateEmployeeId`, `parseQuotedName`, `parseSalary`, `parseMenuChoice`) and reused by `CLIHandler`.

---

## 9. System Architecture

```mermaid
flowchart TD
    Main["main.cpp"] --> CLI["CLIHandler (Console Menus & Input Validation)"]
    CLI --> Service["DirectoryService (Business Logic, Sync & Analytics)"]
    Service --> DB["DatabaseManager (SQLite3 C API + Transactions)"]
    DB --> SQLite[("data/employees.db")]
    Service --> HT["HashTable (O(1) ID Lookup)"]
    Service --> Org["OrgBinaryTree (LCRS Hierarchy)"]
    Service --> AVLId["AVLTree (BY_ID)"]
    Service --> AVLName["AVLTree (BY_NAME)"]
    Service --> Dept["DepartmentDirectory (SinglyLinkedList per Dept)"]
```

- **Read Path:** `CLIHandler` calls `DirectoryService`, which queries the appropriate in-memory DSA structure (`HashTable` for ID, `AVLTree` for name/sorted lists, `OrgBinaryTree` for hierarchy, `DepartmentDirectory` for departments).
- **Write Path:** `DirectoryService` validates invariants, executes the SQLite mutation inside a transaction, and updates all four in-memory structures. If any post-commit in-memory sync fails, `rebuildFromDatabase()` restores memory from SQLite.

---

## 10. Project Folder Structure

```text
Employee_Organisation_Management/
├── .gitignore                   # Excludes build artifacts, local DBs, and IDE files
├── CMakeLists.txt               # Empty placeholder (project compiles directly with g++)
├── README.md                    # Main project documentation
├── TECHNICAL_DOCUMENTATION.md   # Internal module & data-flow reference
├── TESTING_DOCUMENTATION.md     # Test suite & CLI verification records
├── DEMO_GUIDE.md                # Step-by-step live demonstration script
├── DSA_COMPLEXITY_REFERENCE.md  # Student-friendly DSA & complexity reference
├── VIVA_QUESTIONS.md            # Oral viva Q&A preparation guide
├── data/                        # Runtime SQLite storage (employees.db created here)
├── include/
│   ├── cli/CLIHandler.hpp
│   ├── db/DatabaseManager.hpp
│   ├── ds/
│   │   ├── AVLTree.hpp
│   │   ├── HashTable.hpp
│   │   ├── OrgBinaryTree.hpp
│   │   └── SinglyLinkedList.hpp
│   ├── models/Employee.hpp
│   └── service/DirectoryService.hpp
├── src/
│   ├── main.cpp
│   ├── cli/CLIHandler.cpp
│   ├── db/DatabaseManager.cpp
│   ├── ds/
│   │   ├── AVLTree.cpp
│   │   ├── HashTable.cpp
│   │   ├── OrgBinaryTree.cpp
│   │   └── SinglyLinkedList.cpp
│   ├── models/Employee.cpp
│   └── service/DirectoryService.cpp
├── tests/
│   ├── test_avl_tree.cpp
│   ├── test_database.cpp
│   ├── test_directory_service.cpp
│   ├── test_employee.cpp
│   ├── test_hash_table.cpp
│   ├── test_org_binary_tree.cpp
│   └── test_singly_linked_list.cpp
└── third_party/
    └── sqlite/
        ├── sqlite3.c            # Official SQLite3 amalgamation source (kept in repo)
        └── sqlite3.h            # Official SQLite3 amalgamation header (kept in repo)
```

---

## 11. Database Design

`DatabaseManager::open()` enables `PRAGMA foreign_keys = ON;`, and `createEmployeesTable()` executes:

```sql
CREATE TABLE IF NOT EXISTS employees (
    employee_id TEXT PRIMARY KEY,
    name TEXT NOT NULL,
    department TEXT NOT NULL,
    designation TEXT NOT NULL,
    salary REAL NOT NULL,
    manager_id TEXT NULL,
    FOREIGN KEY (manager_id) REFERENCES employees(employee_id) ON DELETE SET NULL
);
```

- **Primary Key:** `employee_id` (`TEXT`)
- **Foreign Key:** `manager_id` references `employees(employee_id)` with `ON DELETE SET NULL`.
- **Initialization:** Because `data/employees.db` is excluded from Git, running the compiled application automatically creates `data/` and `data/employees.db` with an empty `employees` table ready for use.

---

## 12. Installation and Setup (Windows)

1. Install **MSYS2** (`https://www.msys2.org/`) and open the **MSYS2 UCRT64** shell.
2. Install the GCC/G++ toolchain:
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc
   ```
3. Add `C:\msys64\ucrt64\bin` to your Windows **System PATH**.
4. Open **Windows PowerShell** and verify the compiler:
   ```powershell
   g++ --version
   ```
5. Navigate to the project root:
   ```powershell
   cd E:\Employee_Organisation_Management
   ```

---

## 13. Compilation Instructions

First, compile the SQLite3 C amalgamation once:

```powershell
g++ -x c -c third_party/sqlite/sqlite3.c -o third_party/sqlite/sqlite3.o
```

Then compile the complete C++17 application:

```powershell
g++ -std=c++17 -Wall -Wextra -Iinclude -Ithird_party/sqlite src/main.cpp src/cli/CLIHandler.cpp src/service/DirectoryService.cpp src/models/Employee.cpp src/db/DatabaseManager.cpp src/ds/HashTable.cpp src/ds/OrgBinaryTree.cpp src/ds/AVLTree.cpp src/ds/SinglyLinkedList.cpp third_party/sqlite/sqlite3.o -o employee_directory.exe
```

---

## 14. Running the Application

```powershell
.\employee_directory.exe
```

Main Menu:
```text
====================================================
  Employee Directory & Organisation Hierarchy (Grp 7)
  Total Employees: <N>
====================================================
1. Employee Management
2. Employee Search
3. Sorted Employee Directory
4. Organisation Hierarchy
5. Department Management
6. Salary and Department Analytics
7. Exit
```

---

## 15. Input Validation

| Field | Validation Rules |
| :--- | :--- |
| **Employee ID** | Unquoted; must start with uppercase `'E'` followed by `>= 1` digit (e.g., `E001`). Rejects `e001`, `E1.5`, `EABC`, `001`, spaces. |
| **Name** | Mandatory `"..."` quotes; `>= 3` alphabetic chars; internal single spaces allowed; no digits, special chars, or inner leading/trailing spaces. |
| **Department** | Mandatory `"..."` quotes; `>= 2` alphabetic chars; internal single spaces allowed; no digits or special chars. |
| **Designation** | Mandatory `"..."` quotes; `>= 2` alphabetic chars; internal single spaces and internal hyphens allowed; no digits or special chars. |
| **Salary** | Unquoted finite non-negative number (`0`, `75000.50`). Rejects negatives, `NaN`, `Infinity`, `5000abc`, `50.5.5`, blanks. |
| **Manager ID** | Unquoted valid Employee ID format that exists in the system (or blank / `None` for top-level). Rejects self-management and cycles. |
| **Menu Choices** | Strict integer within `[minChoice, maxChoice]`. Rejects `1.5`, `abc`, `2abc`, empty input, and out-of-range numbers. |

---

## 16. Testing

All seven test suites compile with `-std=c++17 -Wall -Wextra`:

```powershell
# 1. Employee Model & Strict Validation
g++ -std=c++17 -Wall -Wextra -Iinclude src/models/Employee.cpp tests/test_employee.cpp -o tests/test_employee.exe
.\tests\test_employee.exe

# 2. SQLite DatabaseManager
g++ -std=c++17 -Wall -Wextra -Iinclude -Ithird_party/sqlite src/models/Employee.cpp src/db/DatabaseManager.cpp tests/test_database.cpp third_party/sqlite/sqlite3.o -o tests/test_database.exe
.\tests\test_database.exe

# 3. HashTable
g++ -std=c++17 -Wall -Wextra -Iinclude src/models/Employee.cpp src/ds/HashTable.cpp tests/test_hash_table.cpp -o tests/test_hash_table.exe
.\tests\test_hash_table.exe

# 4. OrgBinaryTree (LCRS)
g++ -std=c++17 -Wall -Wextra -Iinclude src/models/Employee.cpp src/ds/OrgBinaryTree.cpp tests/test_org_binary_tree.cpp -o tests/test_org_binary_tree.exe
.\tests\test_org_binary_tree.exe

# 5. AVLTree (ID & Name)
g++ -std=c++17 -Wall -Wextra -Iinclude src/models/Employee.cpp src/ds/AVLTree.cpp tests/test_avl_tree.cpp -o tests/test_avl_tree.exe
.\tests\test_avl_tree.exe

# 6. SinglyLinkedList & DepartmentDirectory
g++ -std=c++17 -Wall -Wextra -Iinclude src/models/Employee.cpp src/ds/SinglyLinkedList.cpp tests/test_singly_linked_list.cpp -o tests/test_singly_linked_list.exe
.\tests\test_singly_linked_list.exe

# 7. DirectoryService Integration & Persistence
g++ -std=c++17 -Wall -Wextra -Iinclude -Ithird_party/sqlite src/models/Employee.cpp src/db/DatabaseManager.cpp src/ds/HashTable.cpp src/ds/OrgBinaryTree.cpp src/ds/AVLTree.cpp src/ds/SinglyLinkedList.cpp src/service/DirectoryService.cpp tests/test_directory_service.cpp third_party/sqlite/sqlite3.o -o tests/test_directory_service.exe
.\tests\test_directory_service.exe
```

---

## 17. Sample Data

Example mock hierarchy used for testing and demonstration:

```text
E001 Rohan (CEO)
│
├── E002 Shalini (Technical Manager)
│   ├── E003 Sathya (Software Developer)
│   ├── E005 Arjun (Senior Developer)
│   │   ├── E007 Karthik (Junior Developer)
│   │   └── E018 Harish (QA Engineer)
│   └── E006 Priya (Software Developer)
├── E004 Puneeth (HR Executive)
│   └── E008 Ananya (HR Manager)
│       └── E009 Rahul (HR Executive)
├── E010 Sneha (Finance Manager)
│   └── E011 Vikram (Accountant)
├── E012 Divya (Marketing Manager)
│   ├── E013 Aditya (Marketing Executive)
│   └── E019 Aishwarya (Content Specialist)
├── E014 Nikhil (Sales Manager)
│   └── E015 Keerthi (Sales Executive)
└── E016 Varun (Operations Manager)
    └── E017 Meera (Operations Executive)
```

---

## 18. Time Complexity

Let $n$ = total employees, $h$ = hierarchy depth, $d$ = departments, $k$ = employees in a department.

| Data Structure | Operation | Average Case | Worst Case |
| :--- | :--- | :---: | :---: |
| **HashTable** | `insert()` / `search()` / `remove()` | $O(1)$ | $O(n)$ |
| **HashTable** | `rehash()` | $O(n)$ | $O(n)$ |
| **AVLTree** | `insert()` / `searchById()` (`BY_ID`) / `remove()` | $O(\log n)$ | $O(\log n)$ |
| **AVLTree** | `inorder()` / `preorder()` / `postorder()` | $O(n)$ | $O(n)$ |
| **OrgBinaryTree** | `searchById()` / `insertEmployee()` / `displayHierarchy()` | $O(n)$ | $O(n)$ |
| **OrgBinaryTree** | `displayManagerChain()` / `isDescendant()` | $O(h)$ | $O(n)$ |
| **DepartmentDirectory** | `insertEmployee()` / `deleteEmployeeById()` / `transferEmployee()` | $O(d + k)$ | $O(d + k)$ |

---

## 19. Limitations

- In-memory name and department searches (`AVLTree::searchByName()` and `DepartmentDirectory`) perform exact case-sensitive string comparisons, unlike SQLite's `COLLATE NOCASE`.
- Single-user local CLI without authentication or concurrent multi-process locking.
- Memory safety is enforced via RAII destructors and unit tests rather than an external sanitizer run on Windows.

---

## 20. Future Improvements

- Case-insensitive and partial-substring search in `AVLTree` and `DepartmentDirectory`.
- CSV/JSON import and export for bulk employee onboarding.
- Automated AddressSanitizer / Valgrind checks in CI.

---

## 21. Author and Project Information

- **Project Title:** Employee Directory & Organisation Hierarchy Management System
- **Developed By:** Group 7
