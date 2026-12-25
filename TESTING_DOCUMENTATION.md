# Testing Documentation — Group 7

This document records the actual unit tests, integration tests, and end-to-end CLI persistence tests executed for the **Employee Directory and Organisation Hierarchy Management System**.

All tests were compiled with `g++ -std=c++17 -Wall -Wextra` and exited with code `0` with zero compiler warnings or errors.

---

## 1. Unit & Integration Test Suites

### 1.1 `tests/test_database.cpp` (`DatabaseManager`)
- **What it verifies:**
  - Opening `data/employees.db` and creating the `employees` table.
  - Inserting manager (`TEST_E001`) and subordinate (`TEST_E002`) records.
  - Foreign key constraint enforcement (`TEST_E999` with `NON_EXISTENT_MGR` rejected).
  - Searching by ID, Name (`COLLATE NOCASE`), Department, and retrieving all rows.
  - Updating salary/designation and deleting records.
- **Outcome:** Passed (`SQLite DatabaseManager connectivity & CRUD test passed successfully!`), creating `data/employees.db`.

### 1.2 `tests/test_employee.cpp` (`Employee` Model & Validation)
- **What it verifies:**
  - Valid records with `std::nullopt` manager and `0.0` salary boundary.
  - Rejection of empty and whitespace-only `employeeId`, `name`, `department`, and `designation`.
  - Rejection of negative, `NaN`, `+Inf`, and `-Inf` salaries.
  - Rejection of self-referencing `managerId` and empty/blank optional `managerId`.
  - Formatted output via `formatEmployee()` and `printEmployee()`.
- **Outcome:** Passed (`All Employee model & validation tests passed successfully!`).

### 1.3 `tests/test_hash_table.cpp` (`HashTable`)
- **What it verifies:**
  - Empty table behavior (`search`, `update`, `remove`, `display`) and initial capacity (`10`).
  - Insertion, successful/unsuccessful search, duplicate ID rejection, and record updates.
  - Forced hash collisions in a single bucket and deletion of **head**, **middle**, and **last** nodes.
  - Dynamic rehashing when load factor exceeds `0.75` (capacity `10 -> 20 -> 40`) and post-rehash lookups.
- **Outcome:** Passed (`All HashTable tests passed successfully!`).

### 1.4 `tests/test_org_binary_tree.cpp` (`OrgBinaryTree`)
- **What it verifies:**
  - Empty tree handling, root insertion, multiple direct reports under one manager, and duplicate/invalid-manager/self-management rejection.
  - Searching, direct reports display, full hierarchy display, descendants display, and manager chain display.
  - Circular reporting rejection (`assignManager` from ancestor to descendant).
  - Manager reassignment and safe deletion (rejecting deletion of a manager without reassignment, reassigning to a peer, and promoting a direct report when deleting the root).
- **Outcome:** Passed (`All OrgBinaryTree tests passed successfully!`).

### 1.5 `tests/test_avl_tree.cpp` (`AVLTree`)
- **What it verifies:**
  - Empty tree behavior and all four rotations independently (**LL**, **RR**, **LR**, **RL**).
  - `BY_ID` tree: insertion, duplicate rejection, searching, sorted in-order traversal, pre-order/post-order traversals, and leaf/child/root deletions with `isBalanced()` verification.
  - `BY_NAME` tree: identical names (`"John"`) ordered by `employeeId` tie-breaker, duplicate `(name, id)` rejection, `searchByName()`, and `removeById()`.
- **Outcome:** Passed (`All AVLTree tests passed successfully!`).

### 1.6 `tests/test_singly_linked_list.cpp` (`SinglyLinkedList` & `DepartmentDirectory`)
- **What it verifies:**
  - Empty list operations, insertion, duplicate prevention, and search (found/missing).
  - Deletion of head, middle, and last nodes.
  - `DepartmentDirectory`: cross-department duplicate rejection, department counts, transferring an employee between departments (`Engineering -> HR`), empty/missing department handling, and displaying all departments.
- **Outcome:** Passed (`All SinglyLinkedList & DepartmentDirectory tests passed successfully!`).

### 1.7 `tests/test_directory_service.cpp` (`DirectoryService`)
- **What it verifies:**
  - Empty DB initialization, adding employees, duplicate/invalid-manager rejection.
  - Search by ID, Name, and Department.
  - Updates with department transfer and name re-indexing across all 4 DSA structures (`HashTable`, `OrgBinaryTree`, `idTree_`, `nameTree_`, `DepartmentDirectory`).
  - Manager assignment, circularity rejection, department salary totals/averages, highest-paid employee, and safe deletion with reassignment.
  - Restart persistence: destroying `DirectoryService`, initializing a new `DirectoryService` on the same DB file, and verifying all records and hierarchy links are restored.
- **Outcome:** Passed (`All DirectoryService tests passed successfully!`).

---

## 2. End-to-End CLI & Two-Session Persistence Testing

`.\employee_directory.exe` was tested across two separate process invocations against `data/employees.db`:

1. **Session 1 (Validation, CRUD, & Safe Manager Deletion):**
   - Invalid main menu inputs (`abc`, `99`) were rejected with `"Invalid choice. Please enter a number between 1 and 7."`.
   - Empty ID, empty Name, non-numeric salary (`notanumber`), negative salary (`-500`), and invalid manager (`INVALID_MGR`) were rejected cleanly.
   - Added `E001` (Alice, CEO, `250000`), `E002` (Bob, VP, `180000`, mgr `E001`), `E003` (Charlie, Dev, `120000`, mgr `E002`), and `E004` (Diana, HR Lead, `110000`, mgr `E001`).
   - Displayed `E002` details and handled missing ID `E999`.
   - Deleted manager `E002` with explicit reassignment to `E004`, moving `E003` under `E004`, then exited (`7`).

2. **Session 2 (Restart & Persistence Verification):**
   - On restart, `employee_directory.exe` reported `Total Employees: 3`.
   - Verified AVL sorted displays (by ID and by Name).
   - Verified `OrgBinaryTree` hierarchy and manager chain: `E003 (Charlie) -> E004 (Diana) -> E001 (Alice)`.
   - Verified `DepartmentDirectory` lists (`Executive`, `Engineering`, `HR`) and analytics (`Highest-Paid Employee` and `Highest-Paid Employee Per Department`).
   - Deleted remaining test records (`E003`, `E004`, `E001`) and exited cleanly with code `0`.
