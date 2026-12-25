# DSA Explanation & Time Complexity Reference — Group 7

---

## PART A: Student-Friendly DSA Explanations (With Project Examples)

### 1. Hash Table and FNV-1a Hashing
A **Hash Table** stores key-value records in an array of buckets so we can jump directly to a record using its key (`employeeId`) instead of scanning every employee.
- In `HashTable.cpp`, `computeHash()` uses the **FNV-1a** algorithm: it starts with an offset basis and mixes each character of `employeeId` using XOR and multiplication by a prime, then takes `% capacity_`.
- **Example:** `search("E003")` computes the bucket index for `"E003"` and checks only that bucket's short chain.

### 2. Separate Chaining and Collision Handling
When two different employee IDs produce the same bucket index (`bucketIndex`), it is called a **collision**.
- Instead of overwriting, our `HashTable` uses **separate chaining**: each bucket holds a singly linked list of `HashNode`s (`Employee data`, `HashNode* next`).
- When the load factor (`size_ / capacity_`) would exceed `0.75`, `rehash()` doubles the bucket array (`10 -> 20 -> 40`) and re-links existing nodes so chains stay short.

### 3. Singly Linked List & DepartmentDirectory
A **Singly Linked List** is a chain of `ListNode`s where each node stores an `Employee` and a `next` pointer to the next node.
- In `SinglyLinkedList.hpp`, each department owns its own `SinglyLinkedList`, and `DepartmentDirectory` links departments together as a list of `DepartmentNode`s.
- **Example:** When `E005` moves from `Engineering` to `HR`, `transferEmployee("E005", "HR")` removes `E005`'s node from `Engineering`'s list and inserts it into `HR`'s list.

### 4. Organisation Binary Tree & Left-Child Right-Sibling (LCRS)
In a company, a manager (like `E001` Alice) can have more than two direct reports. To represent a general hierarchy using a **Binary Tree** (maximum 2 child pointers per node), we use **Left-Child Right-Sibling (LCRS)** in `OrgBinaryTree`:
- `firstChild` points to the manager's **first direct report**.
- `nextSibling` points to the **next employee reporting to the same manager**.
- `parent` points back to the **immediate manager** (making `displayManagerChain()` and cycle detection $O(h)$).

### 5. Binary Search Tree (BST) Principles Used by AVLTree
In a **BST**, for any node:
- All keys in the **left subtree** are smaller than the node's key.
- All keys in the **right subtree** are greater than the node's key.
- Therefore, an **in-order traversal** (Left → Node → Right) automatically prints employees in sorted order.

### 6. AVL Balance Factor
A plain BST can become skewed (like a linked list) if IDs are inserted in sorted order (`E001`, `E002`, `E003`). An **AVL Tree** prevents this by tracking `height` at every `AVLNode` and keeping:
$$\text{Balance Factor} = \text{height}(\text{left}) - \text{height}(\text{right}) \in \{-1, 0, +1\}$$

### 7. LL, RR, LR, and RL Rotations
Whenever an insertion or deletion makes $|\text{Balance Factor}| > 1$, `AVLTree::rebalance()` restores balance using one of four rotations:
- **LL (Right Rotation, `rotateRight`):** Left child is left-heavy (e.g., inserting `E030 -> E020 -> E010`).
- **RR (Left Rotation, `rotateLeft`):** Right child is right-heavy (e.g., inserting `E010 -> E020 -> E030`).
- **LR (Left-Right Rotation, `rotateLeftRight`):** Left child is right-heavy (e.g., `E030 -> E010 -> E020`).
- **RL (Right-Left Rotation, `rotateRightLeft`):** Right child is left-heavy (e.g., `E010 -> E030 -> E020`).

### 8. Why Two AVL Trees Are Maintained
`DirectoryService` maintains two independent `AVLTree` instances:
1. `idTree_` (`AVLKeyMode::BY_ID`) — ordered by `employeeId`.
2. `nameTree_` (`AVLKeyMode::BY_NAME`) — ordered by `name`, using `employeeId` as a tie-breaker when two employees share the same name.
Maintaining both lets the user view the directory sorted by **ID** or by **Name** in $O(n)$ without re-sorting on every request.

### 9. How the Four DSA Structures Remain Synchronised
`DirectoryService` is the single coordinator:
- Every mutation first commits to **SQLite** inside a transaction.
- It then applies the matching update to `hashTable_`, `idTree_`, `nameTree_`, `orgTree_`, and `deptDir_`.
- If any in-memory step fails after commit, `rebuildFromDatabase()` clears all four structures and reloads them cleanly from SQLite.

---

## PART B: Time Complexity Table

Let $n$ = total employees, $h$ = hierarchy depth, $d$ = number of departments, $k$ = employees in a department.

| Data Structure | Operation | Average Case | Worst Case | Notes |
| :--- | :--- | :--- | :--- | :--- |
| **Hash Table** | `insert()` | $O(1)$ | $O(n)$ | $O(n)$ when `rehash()` triggers or all keys collide |
| **Hash Table** | `search()` | $O(1)$ | $O(n)$ | Short chains kept by `MAX_LOAD_FACTOR = 0.75` |
| **Hash Table** | `remove()` | $O(1)$ | $O(n)$ | Traverses single bucket chain |
| **Hash Table** | `rehash()` | $O(n)$ | $O(n)$ | Doubles capacity and re-links all $n$ nodes |
| **Singly Linked List** | `insert()` | $O(k)$ | $O(k)$ | Checks duplicate ID and appends at tail |
| **Singly Linked List** | `searchById()` | $O(k)$ | $O(k)$ | Linear traversal from `head_` |
| **Singly Linked List** | `removeById()` | $O(k)$ | $O(k)$ | Linear search + $O(1)$ pointer relink |
| **DepartmentDirectory** | `transferEmployee()` | $O(d + k)$ | $O(d + k)$ | Finds source & target department lists |
| **DepartmentDirectory** | Dept Salary Sum / Avg | $O(d + k)$ | $O(d + k)$ | Finds department + traverses $k$ nodes |
| **AVL Tree** | `insert()` | $O(\log n)$ | $O(\log n)$ | Height always balanced ($O(\log n)$) |
| **AVL Tree** | `searchById()` (`BY_ID`) | $O(\log n)$ | $O(\log n)$ | Binary search along balanced height |
| **AVL Tree** | `remove()` | $O(\log n)$ | $O(\log n)$ | BST delete + $O(\log n)$ rebalancing |
| **AVL Tree** | `inorder()` / `preorder()` / `postorder()` | $O(n)$ | $O(n)$ | Visits every node once |
| **OrgBinaryTree (LCRS)** | `searchById()` | $O(n)$ | $O(n)$ | Recursive traversal of LCRS tree |
| **OrgBinaryTree (LCRS)** | `insertEmployee()` | $O(n)$ | $O(n)$ | Searches for duplicate ID and manager node |
| **OrgBinaryTree (LCRS)** | `displayHierarchy()` | $O(n)$ | $O(n)$ | Visits every employee node once |
| **OrgBinaryTree (LCRS)** | `displayManagerChain()` / Cycle Check | $O(h)$ | $O(n)$ | Walks `parent` pointers to root |
