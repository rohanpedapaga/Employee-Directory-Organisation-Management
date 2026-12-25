# Project Demonstration Guide — Group 7

**Project:** Employee Directory and Organisation Hierarchy Management System (C++17 + SQLite)

Use this step-by-step guide during your college project evaluation. All menu numbers, prompts, and sample outputs match the actual `employee_directory.exe` application.

---

## Sample Dataset Used Throughout the Demo

| Employee ID | Name | Department | Designation | Salary | Manager ID |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `E001` | Alice | Executive | CEO | `250000` | *(blank / None)* |
| `E002` | Bob | Engineering | VP Engineering | `180000` | `E001` |
| `E003` | Charlie | Engineering | Senior Dev | `120000` | `E002` |
| `E004` | Diana | HR | HR Lead | `110000` | `E001` |
| `E005` | Evan | Engineering | Developer | `100000` | `E002` |

*(Tip: Before starting the live demo, ensure `data/employees.db` is empty or delete it so you start cleanly with `Total Employees: 0`.)*

---

## Step 1: Project Introduction (30 seconds)
- **What to say:**
  "Our Group 7 project is an **Employee Directory and Organisation Hierarchy Management System** built in **C++17** with **SQLite** for permanent storage and **four manually implemented data structures**: a Hash Table with separate chaining, an LCRS Binary Tree, two AVL Trees (by ID and by Name), and Department-wise Singly Linked Lists."

---

## Step 2: Application Startup
- **Command:** `.\employee_directory.exe`
- **Expected Output:**
  - Opens `data/employees.db`, creates the `employees` table if needed, loads existing records, and displays the Main Menu (`Total Employees: 0`).
- **What to explain:**
  `main.cpp` initializes `DirectoryService`, which opens SQLite via `DatabaseManager` and rebuilds all four in-memory data structures before handing control to `CLIHandler`.

---

## Step 3: Adding Employees
- **Menu Selection:** `1` (Employee Management) → `1` (Add Employee)
- **Note on Alphabetic Inputs:** All Name, Department, and Designation inputs must be enclosed in double quotes (`"..."`); quotes are stripped before saving.
- **Sample Input (repeat for `E001`–`E005`):**
  - `E001`, `"Alice"`, `"Executive"`, `"CEO"`, `250000`, *(blank)*
  - `E002`, `"Bob"`, `"Engineering"`, `"VP Engineering"`, `180000`, `E001`
  - `E003`, `"Charlie"`, `"Engineering"`, `"Senior Dev"`, `120000`, `E002`
  - `E004`, `"Diana"`, `"HR"`, `"HR Lead"`, `110000`, `E001`
  - `E005`, `"Evan"`, `"Engineering"`, `"Developer"`, `100000`, `E002`
- **Expected Output:** `Employee 'E001' added successfully.` (and similarly for each record).
- **Optional Quick Validation Demo:** Try adding `E001` again → `Error: Duplicate Employee ID 'E001'.`
- **What to explain:**
  Every valid insertion is committed to SQLite inside a transaction and then inserted into the Hash Table, both AVL Trees, the Org Binary Tree, and the Department Singly Linked List.
- **Return to Main Menu:** `0`

---

## Step 4: Searching Employees (ID, Name, Department)
- **Menu Selection:** `2` (Employee Search)
  1. **By ID:** Select `1` → Enter `E003`
     - *Expected:* Displays Charlie's full record via `HashTable::search()` ($O(1)$ average).
  2. **By Name:** Select `2` → Enter `Bob`
     - *Expected:* `E002 | Bob | Engineering | VP Engineering | 180000.00` via `AVLTree::searchByName()`.
  3. **By Department:** Select `3` → Enter `Engineering`
     - *Expected:* Lists `E002`, `E003`, and `E005` (`Count: 3`) via `DepartmentDirectory::displayDepartment()`.
- **Return to Main Menu:** `0`

---

## Step 5: Displaying Sorted Directory (ID & Name)
- **Menu Selection:** `3` (Sorted Employee Directory)
  1. Select `1` (Sorted by ID) → In-order traversal of `idTree_` prints `E001` through `E005`.
  2. Select `2` (Sorted by Name) → In-order traversal of `nameTree_` prints `Alice`, `Bob`, `Charlie`, `Diana`, `Evan`.
- **What to explain:**
  We maintain two separate AVL Trees so both ID-sorted and Name-sorted listings are always balanced and printed in $O(n)$ via in-order traversal.
- **Return to Main Menu:** `0`

---

## Step 6: Displaying the Organisation Hierarchy
- **Menu Selection:** `4` (Organisation Hierarchy)
  1. Select `3` (Display Complete Organisation Hierarchy):
     ```text
     E001 (Alice)
       |- E002 (Bob)
         |- E003 (Charlie)
         |- E005 (Evan)
       |- E004 (Diana)
     ```
  2. Select `4` (Direct Reports) → Enter `E002` → Shows `E003 (Charlie)` and `E005 (Evan)`.
  3. Select `5` (All Descendants) → Enter `E001` → Shows `E002`, `E003`, `E005`, `E004`.
  4. Select `6` (Manager Chain) → Enter `E003` → Shows `E003 (Charlie) -> E002 (Bob) -> E001 (Alice)`.
- **What to explain:**
  Because a manager can have more than 2 direct reports, we use a **Left-Child Right-Sibling (LCRS)** Binary Tree (`firstChild`, `nextSibling`, `parent`).

---

## Step 7: Assigning and Changing Managers (Including Cycle Check)
- **Still in Menu `4` (Organisation Hierarchy):**
  1. **Circular Relationship Test:** Select `1` (Assign Manager) → Employee `E001`, Manager `E003`
     - *Expected:* `Error: Circular reporting relationship rejected.`
  2. **Valid Manager Change:** Select `2` (Change Manager) → Employee `E005`, New Manager `E004`
     - *Expected:* `Manager updated successfully for 'E005'.`
  3. Select `3` (Display Hierarchy) to show `E005 (Evan)` now appears under `E004 (Diana)`.
- **Return to Main Menu:** `0`

---

## Step 8: Department-Wise Employee Lists
- **Menu Selection:** `5` (Department Management)
  1. Select `1` (Display Department-Wise Employee Lists) → Shows `Executive (1)`, `Engineering (3)`, `HR (1)`.
  2. Select `2` (Employee Count in a Department) → Enter `Engineering` → `Department 'Engineering' employee count: 3`.
- **Return to Main Menu:** `0`

---

## Step 9: Salary & Department Analytics
- **Menu Selection:** `6` (Salary and Department Analytics)
  1. Select `1` (Highest-Paid Employee) → Shows `E001` (`Alice`, `250000.00`).
  2. Select `2` (Highest-Paid per Department) → Shows `Executive -> E001`, `Engineering -> E002`, `HR -> E004`.
  3. Select `3` (Average Department Salary) → Enter `Engineering` → `Average salary in 'Engineering': 133333.33`.
  4. Select `4` (Total Department Salary Expenditure) → Enter `Engineering` → `Total salary expenditure in 'Engineering': 400000.00`.
- **Return to Main Menu:** `0`

---

## Step 10: Updating and Deleting Employees
- **Menu Selection:** `1` (Employee Management)
  1. **Update & Transfer Department:** Select `2` (Update Employee) → Enter `E005` → New Name: `Evan`, New Dept: `HR`, New Designation: `HR Analyst`, New Salary: `105000`
     - *Expected:* `Employee 'E005' updated successfully.` (transfers `E005` from `Engineering` linked list to `HR` linked list).
  2. **Safe Manager Deletion:** Select `3` (Delete Employee) → Enter `E002`
     - *Expected:* Prompts that `E002` manages `E003 (Charlie)`, asks for replacement Manager ID → Enter `E004` → `Employee 'E002' deleted successfully.` (`E003` is safely reassigned to `E004`).
- **Return to Main Menu:** `0`

---

## Step 11: Database Persistence Across Restart
1. Select `7` (Exit) → `Exiting Employee Directory System. Goodbye!`
2. Restart the application: `.\employee_directory.exe`
3. **Expected Output:**
   - Main menu shows `Total Employees: 4` (`E001`, `E003`, `E004`, `E005`).
   - Select `4` → `3` to show the updated hierarchy (`E003` and `E005` under `E004`) is completely restored from `data/employees.db`.
4. **What to explain:**
   All changes were persisted in SQLite, and on restart `DirectoryService::rebuildFromDatabase()` re-populated all four manual DSA structures automatically.
