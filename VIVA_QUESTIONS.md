# Viva Questions & Evaluation Preparation — Group 7

---

## A. Project Overview and Architecture

**Q1. What is the main goal of your project?**
To build a C++17 command-line system that manages employee records, department groupings, and reporting hierarchies using four manually implemented data structures backed by permanent SQLite storage.

**Q2. Why did you choose these four specific data structures?**
Each solves a different problem efficiently: `HashTable` gives $O(1)$ ID lookup, `AVLTree` maintains sorted order by ID and Name, `OrgBinaryTree` models the reporting hierarchy, and `SinglyLinkedList` groups employees by department.

**Q3. Why did you not use STL containers like `std::map` or `std::unordered_map`?**
Because the project's DSA requirement is to implement Hash Tables, Linked Lists, Binary Trees, and AVL Trees manually using pointers and dynamic memory allocation.

**Q4. What is the role of `DirectoryService`?**
`DirectoryService` acts as the central coordinator between `DatabaseManager` (SQLite) and the four in-memory data structures, enforcing business rules and keeping all structures synchronized.

**Q5. Why did you separate `CLIHandler` from `DirectoryService`?**
Separating UI (`CLIHandler`) from business logic (`DirectoryService`) keeps the code modular, easier to test (`test_directory_service.cpp` tests logic without CLI input), and easier to maintain.

---

## B. Hashing and Collision Handling

**Q6. How does your `HashTable` compute bucket indices?**
It uses the FNV-1a hash function in `computeHash()`, iterating over each character of `employeeId` and taking modulo `capacity_`.

**Q7. What happens when two employee IDs produce the same hash index?**
That is a collision. Our `HashTable` resolves it using **separate chaining**: both employees are stored as `HashNode`s linked together in the same bucket's linked list.

**Q8. What is the initial capacity and load factor threshold of your `HashTable`?**
`INITIAL_CAPACITY` is `10`, and `MAX_LOAD_FACTOR` is `0.75`.

**Q9. What happens when the load factor exceeds 0.75?**
`rehash()` doubles the bucket array capacity (`capacity_ * 2`), recomputes each node's bucket index, and re-links existing `HashNode`s into the new buckets.

**Q10. How do you handle deleting a node from a hash bucket?**
`HashTable::remove()` tracks `prev` and `current` pointers so it can safely delete the first node (`buckets_[index] = current->next`), a middle node, or the last node (`prev->next = current->next`).

---

## C. Linked Lists

**Q11. How are department-wise records stored?**
Each department has a `SinglyLinkedList` of `ListNode`s (`Employee data`, `ListNode* next`), and `DepartmentDirectory` stores all departments in a linked list of `DepartmentNode`s.

**Q12. How do you prevent duplicate employees inside a `SinglyLinkedList`?**
Before inserting, `SinglyLinkedList::insert()` calls `searchById()` and returns `false` if the `employeeId` already exists.

**Q13. What happens when an employee's department changes?**
`DirectoryService::updateEmployee()` calls `DepartmentDirectory::transferEmployee()`, which removes the employee from the old department's `SinglyLinkedList`, updates the `department` field, and inserts them into the new department's list.

**Q14. How are department salary totals and averages calculated?**
`DirectoryService::getDepartmentTotalSalary()` gets the department's `SinglyLinkedList` via `getDepartmentList()` and sums `data.salary` by traversing `ListNode*` pointers; `getDepartmentAverageSalary()` divides that total by `countInDepartment()`.

---

## D. Binary Trees and Organisation Hierarchy

**Q15. Why is the organisation hierarchy represented using LCRS?**
A standard binary tree allows only 2 children per node, whereas a manager can have many direct reports. **Left-Child Right-Sibling (LCRS)** uses `firstChild` for the first direct report and `nextSibling` for peers, representing any N-ary hierarchy in a binary tree structure.

**Q16. What pointers does each `OrgNode` contain?**
`firstChild` (first direct report), `nextSibling` (next employee under the same manager), and `parent` (immediate manager).

**Q17. How do you display the manager chain of an employee?**
`OrgBinaryTree::displayManagerChain()` starts at the employee's `OrgNode` and follows `parent` pointers upward until `parent == nullptr`.

**Q18. How do you prevent circular manager relationships?**
`OrgBinaryTree::isDescendant()` and `DirectoryService::wouldCreateCycle()` walk upward from the proposed manager's `parent` pointers; if they reach the employee being assigned, the assignment is rejected.

**Q19. What happens when a manager is deleted?**
`OrgBinaryTree::removeEmployee()` and `DirectoryService::deleteEmployee()` refuse to delete a manager who has direct reports (`firstChild != nullptr`) unless a valid `reassignReportsToId` is provided. All direct reports are reassigned before deleting the manager node.

**Q20. What if you delete the CEO and promote one of their direct reports?**
`OrgBinaryTree::removeEmployee()` detects that the replacement manager is a descendant (`isDescendant`), promotes them to the deleted node's `parent` level first, and moves all remaining direct reports under them.

---

## E. BST and AVL Trees

**Q21. What is the difference between a BST and an AVL tree?**
A regular BST can become skewed ($O(n)$ height) on sorted insertions. An AVL tree is a self-balancing BST that keeps the balance factor of every node in $\{-1, 0, +1\}$, guaranteeing $O(\log n)$ height.

**Q22. How is the balance factor calculated?**
`getBalanceFactor(node) = getHeight(node->left) - getHeight(node->right)`, where `nullptr` has height `0` and a leaf has height `1`.

**Q23. What are the four AVL rotations?**
1. **LL (Right Rotation)** — `rotateRight()`
2. **RR (Left Rotation)** — `rotateLeft()`
3. **LR (Left-Right Rotation)** — `rotateLeftRight()`
4. **RL (Right-Left Rotation)** — `rotateRightLeft()`

**Q24. Why do you maintain two AVL trees?**
`idTree_` (`AVLKeyMode::BY_ID`) keeps employees sorted by `employeeId`, while `nameTree_` (`AVLKeyMode::BY_NAME`) keeps them sorted alphabetically by `name`.

**Q25. How do you handle two employees with the exact same name in the Name AVL tree?**
`compareEmployees()` uses `employeeId` as a secondary tie-breaker key when `a.name == b.name`, so both employees are stored without collision.

**Q26. How do you delete a node with two children in `AVLTree`?**
`removeNode()` finds the **inorder successor** (minimum node in the right subtree via `findMinNode()`), copies its data into the target node, deletes the successor from the right subtree, and rebalances upward.

**Q27. What happens to `nameTree_` when an employee's name is updated?**
Since changing the name changes the BST key, `DirectoryService::updateEmployee()` removes the old entry from `nameTree_` (`removeById`) and inserts the updated record (`insert`) so BST ordering remains valid.

---

## F. SQLite and Database Integration

**Q28. Why use SQLite instead of plain text or binary files?**
SQLite provides ACID transactions, primary/foreign key constraints, structured SQL queries, and reliable persistence in a single local file (`data/employees.db`) without needing a separate database server.

**Q29. What is the schema of the `employees` table?**
`employee_id TEXT PRIMARY KEY`, `name TEXT NOT NULL`, `department TEXT NOT NULL`, `designation TEXT NOT NULL`, `salary REAL NOT NULL`, `manager_id TEXT NULL` with `FOREIGN KEY (manager_id) REFERENCES employees(employee_id) ON DELETE SET NULL`.

**Q30. Why do you use prepared statements (`sqlite3_prepare_v2`)?**
Prepared statements safely bind parameters (`sqlite3_bind_text`, `sqlite3_bind_double`, `sqlite3_bind_null`), prevent SQL injection, and handle special characters in names cleanly.

**Q31. Why is `PRAGMA foreign_keys = ON;` executed in `DatabaseManager::open()`?**
SQLite disables foreign key enforcement by default per connection, so enabling it ensures invalid `manager_id` references are rejected at the database level.

**Q32. How is data restored after restarting the application?**
`DirectoryService::initialize()` calls `rebuildFromDatabase()`, which loads all rows from SQLite in two passes: first inserting all records into all structures, then linking manager relationships in `OrgBinaryTree`.

---

## G. C++ Implementation and Memory Management

**Q33. How do you prevent memory leaks in your manual data structures?**
Every DSA class (`HashTable`, `OrgBinaryTree`, `AVLTree`, `SinglyLinkedList`, `DepartmentDirectory`) has a destructor (`~ClassName()`) that calls `clear()` to `delete` every dynamically allocated node.

**Q34. Why did you delete the copy constructor and copy assignment operator (`= delete`) in your DSA classes?**
To prevent accidental shallow copies of raw pointers, which would cause double-free bugs or dangling pointers when one copy is destroyed.

**Q35. How do you manage SQLite statement handles safely?**
`DatabaseManager.cpp` uses a small RAII `PreparedStatement` wrapper class whose destructor automatically calls `sqlite3_finalize(stmt_)` on every return path.

---

## H. Testing and Edge Cases

**Q36. How did you test your project?**
We wrote 7 independent unit/integration test suites (`tests/test_*.cpp`) plus a two-session end-to-end CLI persistence test on `employee_directory.exe`.

**Q37. How did you test hash collisions deterministically?**
`test_hash_table.cpp` finds 4 employee IDs that map to the same bucket index (`targetBucket = 3`) and tests deleting the head, middle, and tail nodes of that bucket's chain.

**Q38. What happens if an in-memory sync fails after SQLite commits?**
`DirectoryService` calls `rebuildFromDatabase()` to clear all four in-memory structures and reload the consistent committed state from SQLite.

---

## PART 5: Important Evaluation Questions

### 1. What is the main problem your project solves?
It solves the problem of managing an organisation's employee directory, department grouping, and reporting hierarchy simultaneously—combining fast $O(1)$ ID lookup, $O(\log n)$ sorted views, and hierarchy/chain queries with permanent SQLite persistence.

### 2. What is the most important DSA concept in your project?
Maintaining **four synchronized manual data structures** where each structure is chosen for the exact operation it performs best (Hash Table for ID lookup, AVL Trees for sorted order, LCRS Binary Tree for hierarchy, and Singly Linked Lists for departments).

### 3. What makes your implementation different from a basic CRUD application?
A basic CRUD app just reads and writes rows to a database. Our project implements all four core data structures manually with raw pointers, custom rotations, separate chaining, LCRS tree links, cycle detection, safe manager deletion with subordinate reassignment, and transactional DB-to-memory synchronization.

### 4. What are the limitations?
- In-memory name and department comparisons are case-sensitive exact matches (unlike SQLite's `COLLATE NOCASE`).
- Memory safety is verified through RAII destructors and unit tests rather than an external sanitizer run (such as Valgrind/ASan).
- Single-user local CLI without authentication or concurrent multi-user locking.

### 5. What would you improve if given more development time?
- Add case-insensitive/prefix search in `AVLTree` and `DepartmentDirectory`.
- Add CSV/JSON export and import for bulk employee onboarding.
- Add an automated memory-leak check in CI (e.g., AddressSanitizer on Linux/GCC).
