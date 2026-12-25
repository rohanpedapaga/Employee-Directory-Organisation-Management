# Technical Documentation — Group 7

This document describes the internal architecture, classes, function signatures, and data flow between **SQLite** and the **four manually implemented DSA structures**.

---

## 1. Layered Architecture Overview

```text
  [ main.cpp ]
       |
       v
  [ CLIHandler ]  (Console I/O & menu routing)
       |
       v
  [ DirectoryService ]  (Business rules, transactions, sync & analytics)
       |
       +---> [ DatabaseManager ] ---> data/employees.db (SQLite3)
       |
       +---> [ HashTable ]            (ID -> Employee lookup)
       +---> [ OrgBinaryTree ]        (LCRS hierarchy)
       +---> [ AVLTree (BY_ID) ]      (Sorted by employeeId)
       +---> [ AVLTree (BY_NAME) ]    (Sorted by name, then employeeId)
       +---> [ DepartmentDirectory ]  (Department -> SinglyLinkedList)
```

---

## 2. Employee Model and Validation

**Files:** `include/models/Employee.hpp`, `src/models/Employee.cpp`

`struct Employee` holds:
- `std::string employeeId`
- `std::string name`
- `std::string department`
- `std::string designation`
- `double salary`
- `std::optional<std::string> managerId`

Validation functions:
- `validateEmployeeId()` — requires uppercase `'E'` followed by at least one digit (`E001`).
- `validateName()` (`>= 3` alphabetic chars), `validateDepartment()` (`>= 2` alphabetic chars), `validateDesignation()` (`>= 2` alphabetic chars, internal hyphens allowed) — reject digits, invalid special characters, and leading/trailing/consecutive spaces.
- `parseQuotedName()`, `parseQuotedDepartment()`, `parseQuotedDesignation()` — require opening and closing double quotation marks (`"..."`), extract the inner text without quotes, and run the corresponding text validator.
- `parseSalary()` & `validateSalary()` — reject non-numeric, negative, `NaN`, `Infinity`, multiple decimal points, and out-of-range values.
- `parseMenuChoice()` — requires strict integer within `[minChoice, maxChoice]`, catching `std::out_of_range`.
- `validateManagerId()` — allows `std::nullopt`, requires valid `E`+digits format, and rejects `*managerId == employeeId`.
- `validateEmployee()` — runs all field checks in sequence and populates an optional error string.
- `formatEmployee()` and `printEmployee()` — format employee records for terminal display.

---

## 3. DatabaseManager and SQLite Integration

**Files:** `include/db/DatabaseManager.hpp`, `src/db/DatabaseManager.cpp`

`DatabaseManager` wraps the SQLite3 C API (`sqlite3*`) using an internal RAII `PreparedStatement` helper so every `sqlite3_stmt*` is finalized automatically.

Key methods:
- `open()` — creates parent directories if needed, opens `data/employees.db`, and executes `PRAGMA foreign_keys = ON;`.
- `createEmployeesTable()` — creates `employees` with `employee_id TEXT PRIMARY KEY` and `FOREIGN KEY (manager_id) REFERENCES employees(employee_id) ON DELETE SET NULL`.
- `beginTransaction()`, `commitTransaction()`, `rollbackTransaction()` — transaction control via prepared statements.
- `insertEmployee()`, `updateEmployee()`, `deleteEmployee()` — parameterized `INSERT`, `UPDATE`, and `DELETE` prepared statements.
- `getEmployeeById()`, `getAllEmployees()`, `searchEmployeesByName()`, `searchEmployeesByDepartment()` — parameterized `SELECT` queries returning `Employee` objects.
- `getLastError()` — returns the latest SQLite or validation error string.

---

## 4. HashTable (Separate Chaining)

**Files:** `include/ds/HashTable.hpp`, `src/ds/HashTable.cpp`

- **Representation:** Dynamically allocated bucket array `HashNode** buckets_` with `INITIAL_CAPACITY = 10` and `MAX_LOAD_FACTOR = 0.75`. Each `HashNode` stores `Employee data` and `HashNode* next`.
- **Hashing:** `computeHash()` implements FNV-1a 64-bit hashing modulo `capacity_`.
- **Operations:**
  - `insert(const Employee&)` — rejects duplicate `employeeId`, calls `rehash()` if `(size_ + 1) / capacity_ > 0.75`, and prepends a new `HashNode` to `buckets_[index]`.
  - `search(const std::string&)` — returns `Employee*` / `const Employee*` in $O(1)$ average time.
  - `update(const Employee&)` — locates the node and updates `node->data`.
  - `remove(const std::string&)` — handles deleting the head, middle, or last node in a bucket chain.
  - `rehash()` — doubles `capacity_`, allocates a new bucket array, and re-links existing `HashNode`s without reallocating them.
  - `clear()` & `~HashTable()` — frees all nodes and `buckets_`.

---

## 5. OrgBinaryTree (LCRS Binary Tree)

**Files:** `include/ds/OrgBinaryTree.hpp`, `src/ds/OrgBinaryTree.cpp`

- **Representation:** Each `OrgNode` stores `employeeId`, `name`, `OrgNode* firstChild` (first direct report), `OrgNode* nextSibling` (next peer under the same manager), and `OrgNode* parent` (immediate manager, or `nullptr` for top-level nodes).
- **Key Operations:**
  - `insertEmployee()` — prevents duplicate IDs, self-management, and invalid manager IDs.
  - `assignManager()` & `changeManager()` — checks `isDescendant(empNode, mgrNode)` by walking `parent` pointers to reject circular reporting, then calls `detachNode()` and `attachAsChild()` / `attachAsTopLevel()`.
  - `searchById()` — recursive pre-order traversal (`findNode()`).
  - `removeEmployee(employeeId, reassignReportsToId)` — if `target->firstChild != nullptr`, requires a valid `reassignReportsToId != employeeId`. If the replacement manager is inside `target`'s subtree, promotes them to `target->parent` first, moves all remaining children under them, and then deletes `target`.
  - `displayHierarchy()`, `displayDirectReports()`, `displayAllDescendants()`, `displayManagerChain()`.

---

## 6. AVLTree (ID-Based and Name-Based)

**Files:** `include/ds/AVLTree.hpp`, `src/ds/AVLTree.cpp`

- **Representation:** `AVLNode` holds `Employee data`, `AVLNode* left`, `AVLNode* right`, and `int height` (leaf height = `1`, `nullptr` = `0`).
- **Key Modes (`AVLKeyMode`):**
  - `BY_ID`: compares `employeeId`.
  - `BY_NAME`: compares `name` first, then `employeeId` as a secondary tie-breaker for employees with identical names.
- **Rotations & Balancing:**
  - `getBalanceFactor()` computes `getHeight(left) - getHeight(right)`.
  - `rebalance()` applies `rotateRight()` (LL), `rotateLeft()` (RR), `rotateLeftRight()` (LR), or `rotateRightLeft()` (RL) when `|balance| > 1`.
- **Operations:**
  - `insert()`, `remove()`, `removeById()` (handling leaf, 1-child, and 2-child inorder-successor cases), `searchById()`, `searchByName()`, `inorder()`, `preorder()`, `postorder()`, `isBalanced()`, and `clear()`.

---

## 7. SinglyLinkedList and DepartmentDirectory

**Files:** `include/ds/SinglyLinkedList.hpp`, `src/ds/SinglyLinkedList.cpp`

- **`SinglyLinkedList`:** Manual linked list of `ListNode` (`Employee data`, `ListNode* next`) supporting `insert()` (duplicate-checked), `removeById()` (head, middle, tail), `searchById()`, `update()`, `display()`, `count()`, `head()`, and `clear()`.
- **`DepartmentDirectory`:** Manual linked list of `DepartmentNode` (`departmentName`, `SinglyLinkedList employees`, `DepartmentNode* next`) supporting:
  - `insertEmployee()`, `deleteEmployeeById()`, `searchEmployeeById()`
  - `transferEmployee()` (removes from source department's list, updates `department`, inserts into target department's list)
  - `countInDepartment()`, `getDepartmentList()`, `displayDepartment()`, `displayAllDepartments()`, `displayHighestPaidPerDepartment()`

---

## 8. DirectoryService Synchronization Flow

**Files:** `include/service/DirectoryService.hpp`, `src/service/DirectoryService.cpp`

`DirectoryService` owns `DatabaseManager`, `HashTable`, `OrgBinaryTree`, two `AVLTree` instances (`idTree_`, `nameTree_`), and `DepartmentDirectory`.

- **Startup (`initialize()` / `rebuildFromDatabase()`):**
  1. Opens SQLite and ensures the `employees` table exists.
  2. Reads all rows via `db_.getAllEmployees()`.
  3. **Pass 1:** Validates each `Employee` and inserts into `hashTable_`, `idTree_`, `nameTree_`, `deptDir_`, and as top-level nodes in `orgTree_`.
  4. **Pass 2:** Links `managerId` relationships in `orgTree_` (ensuring arbitrary SQLite row order never fails due to a child appearing before its manager).
- **Mutations (`addEmployee`, `updateEmployee`, `deleteEmployee`, `assignManager`):**
  1. Validate inputs and hierarchy invariants (duplicates, missing managers, cycles, subordinate reassignment).
  2. Execute SQLite changes inside `beginTransaction()` ... `commitTransaction()` (calling `rollbackTransaction()` on any SQLite failure).
  3. Update all four in-memory structures. If any post-commit in-memory step fails, `rebuildFromDatabase()` restores memory directly from SQLite.

---

## 9. CLIHandler and Execution Flow

**Files:** `include/cli/CLIHandler.hpp`, `src/cli/CLIHandler.cpp`, `src/main.cpp`

`main()` instantiates `DirectoryService("data/employees.db")`, calls `initialize()`, and starts `CLIHandler::run()`. `CLIHandler` handles only console menus, input parsing/validation (`readLine`, `readNonEmpty`, `readValidSalary`, `readMenuChoice`), and formatted output, delegating all state changes and queries to `DirectoryService`.
