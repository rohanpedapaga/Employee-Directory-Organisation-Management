#include "service/DirectoryService.hpp"

#include <vector>

DirectoryService::DirectoryService(const std::string& dbPath)
    : db_(dbPath),
      idTree_(AVLKeyMode::BY_ID),
      nameTree_(AVLKeyMode::BY_NAME) {}

void DirectoryService::clearAllDataStructures() {
    hashTable_.clear();
    orgTree_.clear();
    idTree_.clear();
    nameTree_.clear();
    deptDir_.clear();
}

bool DirectoryService::initialize() {
    if (!db_.open()) {
        lastError_ = "Database open failed: " + db_.getLastError();
        return false;
    }

    if (!db_.createEmployeesTable()) {
        lastError_ = "Table creation failed: " + db_.getLastError();
        return false;
    }

    return rebuildFromDatabase();
}

bool DirectoryService::rebuildFromDatabase() {
    clearAllDataStructures();

    std::vector<Employee> records = db_.getAllEmployees();
    if (!db_.getLastError().empty()) {
        lastError_ = "Failed to load employees from database: " + db_.getLastError();
        return false;
    }

    // Pass 1: Validate every record and insert into HashTable, AVL trees,
    // DepartmentDirectory, and as top-level nodes in OrgBinaryTree.
    for (const Employee& emp : records) {
        std::string validationErr;
        if (!validateEmployee(emp, &validationErr)) {
            clearAllDataStructures();
            lastError_ = "Invalid database record for ID '" + emp.employeeId + "': " + validationErr;
            return false;
        }

        if (!hashTable_.insert(emp) ||
            !idTree_.insert(emp) ||
            !nameTree_.insert(emp) ||
            !deptDir_.insertEmployee(emp) ||
            !orgTree_.insertEmployee(emp.employeeId, emp.name, std::nullopt, emp.designation)) {
            clearAllDataStructures();
            lastError_ = "Inconsistent or duplicate database record for ID: " + emp.employeeId;
            return false;
        }
    }

    // Pass 2: Link manager-subordinate relationships in OrgBinaryTree.
    for (const Employee& emp : records) {
        if (emp.managerId.has_value()) {
            if (!orgTree_.assignManager(emp.employeeId, *emp.managerId)) {
                clearAllDataStructures();
                lastError_ = "Inconsistent hierarchy in database for employee '" +
                             emp.employeeId + "' with manager '" + *emp.managerId + "'.";
                return false;
            }
        }
    }

    lastError_.clear();
    return true;
}

bool DirectoryService::addEmployee(const Employee& employee) {
    std::string validationErr;
    if (!validateEmployee(employee, &validationErr)) {
        lastError_ = validationErr;
        return false;
    }

    if (hashTable_.search(employee.employeeId) != nullptr) {
        lastError_ = "Duplicate employee ID: " + employee.employeeId;
        return false;
    }

    if (employee.managerId.has_value()) {
        if (hashTable_.search(*employee.managerId) == nullptr) {
            lastError_ = "Manager ID not found: " + *employee.managerId;
            return false;
        }
    }

    if (!db_.beginTransaction()) {
        lastError_ = "Failed to begin transaction: " + db_.getLastError();
        return false;
    }

    if (!db_.insertEmployee(employee)) {
        lastError_ = "Database insert failed: " + db_.getLastError();
        db_.rollbackTransaction();
        return false;
    }

    if (!db_.commitTransaction()) {
        lastError_ = "Database commit failed: " + db_.getLastError();
        db_.rollbackTransaction();
        return false;
    }

    if (!hashTable_.insert(employee) ||
        !idTree_.insert(employee) ||
        !nameTree_.insert(employee) ||
        !orgTree_.insertEmployee(employee) ||
        !deptDir_.insertEmployee(employee)) {
        rebuildFromDatabase();
        lastError_ = "In-memory synchronization failed after insert; rebuilt from SQLite.";
        return false;
    }

    lastError_.clear();
    return true;
}

bool DirectoryService::updateEmployee(
    const std::string& employeeId,
    const std::string& newName,
    const std::string& newDepartment,
    const std::string& newDesignation,
    double newSalary) {
    const Employee* existing = hashTable_.search(employeeId);
    if (existing == nullptr) {
        lastError_ = "Employee not found: " + employeeId;
        return false;
    }

    Employee updated = *existing;
    updated.name = newName;
    updated.department = newDepartment;
    updated.designation = newDesignation;
    updated.salary = newSalary;

    std::string validationErr;
    if (!validateEmployee(updated, &validationErr)) {
        lastError_ = validationErr;
        return false;
    }

    const std::string oldName = existing->name;
    const std::string oldDepartment = existing->department;

    if (!db_.beginTransaction()) {
        lastError_ = "Failed to begin transaction: " + db_.getLastError();
        return false;
    }

    if (!db_.updateEmployee(updated)) {
        lastError_ = "Database update failed: " + db_.getLastError();
        db_.rollbackTransaction();
        return false;
    }

    if (!db_.commitTransaction()) {
        lastError_ = "Database commit failed: " + db_.getLastError();
        db_.rollbackTransaction();
        return false;
    }

    // Synchronize HashTable
    bool syncOk = hashTable_.update(updated);

    // Synchronize ID-based AVL Tree
    if (syncOk) {
        Employee* idEmp = idTree_.searchById(employeeId);
        if (idEmp != nullptr) {
            *idEmp = updated;
        } else {
            syncOk = false;
        }
    }

    // Synchronize Name-based AVL Tree (re-insert if name changed to preserve BST ordering)
    if (syncOk) {
        if (oldName != updated.name) {
            syncOk = nameTree_.removeById(employeeId) && nameTree_.insert(updated);
        } else {
            Employee* nameEmp = nameTree_.searchById(employeeId);
            if (nameEmp != nullptr) {
                *nameEmp = updated;
            } else {
                syncOk = false;
            }
        }
    }

    // Synchronize OrgBinaryTree
    if (syncOk) {
        OrgNode* orgNode = orgTree_.searchById(employeeId);
        if (orgNode != nullptr) {
            orgNode->name = updated.name;
            orgNode->designation = updated.designation;
        } else {
            syncOk = false;
        }
    }

    // Synchronize DepartmentDirectory
    if (syncOk) {
        if (oldDepartment != updated.department) {
            syncOk = deptDir_.transferEmployee(employeeId, updated.department);
        }
        if (syncOk) {
            Employee* deptEmp = deptDir_.searchEmployeeById(employeeId);
            if (deptEmp != nullptr) {
                *deptEmp = updated;
            } else {
                syncOk = false;
            }
        }
    }

    if (!syncOk) {
        rebuildFromDatabase();
        lastError_ = "In-memory synchronization failed after update; rebuilt from SQLite.";
        return false;
    }

    lastError_.clear();
    return true;
}

bool DirectoryService::isOrgDescendant(const OrgNode* ancestor, const OrgNode* target) const {
    const OrgNode* current = target;
    while (current != nullptr) {
        if (current == ancestor) {
            return true;
        }
        current = current->parent;
    }
    return false;
}

bool DirectoryService::updateEmployeeManagerInMemory(
    const std::string& employeeId,
    const std::optional<std::string>& newManagerId) {
    Employee* htEmp = hashTable_.search(employeeId);
    Employee* idEmp = idTree_.searchById(employeeId);
    Employee* nameEmp = nameTree_.searchById(employeeId);
    Employee* deptEmp = deptDir_.searchEmployeeById(employeeId);

    if (htEmp == nullptr || idEmp == nullptr || nameEmp == nullptr || deptEmp == nullptr) {
        return false;
    }

    htEmp->managerId = newManagerId;
    idEmp->managerId = newManagerId;
    nameEmp->managerId = newManagerId;
    deptEmp->managerId = newManagerId;
    return true;
}

bool DirectoryService::deleteEmployee(
    const std::string& employeeId,
    const std::optional<std::string>& reassignReportsToId) {
    const Employee* existing = hashTable_.search(employeeId);
    const OrgNode* targetNode = orgTree_.searchById(employeeId);
    if (existing == nullptr || targetNode == nullptr) {
        lastError_ = "Employee not found: " + employeeId;
        return false;
    }

    const OrgNode* newManagerNode = nullptr;
    bool promoteDescendant = false;

    if (targetNode->firstChild != nullptr) {
        if (!reassignReportsToId.has_value()) {
            lastError_ = "Cannot delete manager '" + employeeId +
                         "' without reassigning direct reports.";
            return false;
        }
        if (*reassignReportsToId == employeeId) {
            lastError_ = "Cannot reassign reports to the employee being deleted.";
            return false;
        }
        newManagerNode = orgTree_.searchById(*reassignReportsToId);
        if (newManagerNode == nullptr) {
            lastError_ = "Reassignment manager ID not found: " + *reassignReportsToId;
            return false;
        }
        promoteDescendant = isOrgDescendant(targetNode, newManagerNode);
    }

    // Collect direct report IDs before mutating SQLite or trees.
    std::vector<std::string> directReportIds;
    for (const OrgNode* child = targetNode->firstChild; child != nullptr; child = child->nextSibling) {
        if (!promoteDescendant || child->employeeId != *reassignReportsToId) {
            directReportIds.push_back(child->employeeId);
        }
    }

    std::optional<std::string> targetParentId = existing->managerId;

    if (!db_.beginTransaction()) {
        lastError_ = "Failed to begin transaction: " + db_.getLastError();
        return false;
    }

    // If the replacement manager is a descendant of the deleted manager, promote them in SQLite first.
    if (promoteDescendant) {
        const Employee* mgrData = hashTable_.search(*reassignReportsToId);
        if (mgrData == nullptr) {
            db_.rollbackTransaction();
            lastError_ = "Inconsistent manager record: " + *reassignReportsToId;
            return false;
        }
        Employee promoted = *mgrData;
        promoted.managerId = targetParentId;
        if (!db_.updateEmployee(promoted)) {
            lastError_ = "Failed to promote replacement manager in SQLite: " + db_.getLastError();
            db_.rollbackTransaction();
            return false;
        }
    }

    // Reassign all remaining direct reports in SQLite.
    for (const std::string& childId : directReportIds) {
        const Employee* childData = hashTable_.search(childId);
        if (childData == nullptr) {
            db_.rollbackTransaction();
            lastError_ = "Inconsistent subordinate record: " + childId;
            return false;
        }
        Employee updatedChild = *childData;
        updatedChild.managerId = reassignReportsToId;
        if (!db_.updateEmployee(updatedChild)) {
            lastError_ = "Failed to reassign subordinate in SQLite: " + db_.getLastError();
            db_.rollbackTransaction();
            return false;
        }
    }

    if (!db_.deleteEmployee(employeeId)) {
        lastError_ = "Database delete failed: " + db_.getLastError();
        db_.rollbackTransaction();
        return false;
    }

    if (!db_.commitTransaction()) {
        lastError_ = "Database commit failed: " + db_.getLastError();
        db_.rollbackTransaction();
        return false;
    }

    // Synchronize in-memory data structures.
    bool syncOk = true;
    if (promoteDescendant) {
        syncOk = updateEmployeeManagerInMemory(*reassignReportsToId, targetParentId);
    }
    for (const std::string& childId : directReportIds) {
        if (!syncOk) break;
        syncOk = updateEmployeeManagerInMemory(childId, reassignReportsToId);
    }

    if (syncOk) {
        syncOk = orgTree_.removeEmployee(employeeId, reassignReportsToId) &&
                 hashTable_.remove(employeeId) &&
                 idTree_.removeById(employeeId) &&
                 nameTree_.removeById(employeeId) &&
                 deptDir_.deleteEmployeeById(employeeId);
    }

    if (!syncOk) {
        rebuildFromDatabase();
        lastError_ = "In-memory synchronization failed after delete; rebuilt from SQLite.";
        return false;
    }

    lastError_.clear();
    return true;
}

bool DirectoryService::wouldCreateCycle(
    const std::string& employeeId,
    const std::string& managerId) const {
    const OrgNode* empNode = orgTree_.searchById(employeeId);
    const OrgNode* mgrNode = orgTree_.searchById(managerId);
    if (empNode == nullptr || mgrNode == nullptr) {
        return false;
    }
    return isOrgDescendant(empNode, mgrNode);
}

bool DirectoryService::assignManager(
    const std::string& employeeId,
    const std::optional<std::string>& managerId) {
    const Employee* existing = hashTable_.search(employeeId);
    if (existing == nullptr) {
        lastError_ = "Employee not found: " + employeeId;
        return false;
    }

    if (managerId.has_value()) {
        if (*managerId == employeeId) {
            lastError_ = "An employee cannot manage themselves.";
            return false;
        }
        if (hashTable_.search(*managerId) == nullptr) {
            lastError_ = "Manager ID not found: " + *managerId;
            return false;
        }
        if (wouldCreateCycle(employeeId, *managerId)) {
            lastError_ = "Circular reporting relationship rejected.";
            return false;
        }
    }

    Employee updated = *existing;
    updated.managerId = managerId;

    if (!db_.beginTransaction()) {
        lastError_ = "Failed to begin transaction: " + db_.getLastError();
        return false;
    }

    if (!db_.updateEmployee(updated)) {
        lastError_ = "Database manager update failed: " + db_.getLastError();
        db_.rollbackTransaction();
        return false;
    }

    if (!db_.commitTransaction()) {
        lastError_ = "Database commit failed: " + db_.getLastError();
        db_.rollbackTransaction();
        return false;
    }

    if (!updateEmployeeManagerInMemory(employeeId, managerId) ||
        !orgTree_.changeManager(employeeId, managerId)) {
        rebuildFromDatabase();
        lastError_ = "In-memory synchronization failed after manager assignment; rebuilt from SQLite.";
        return false;
    }

    lastError_.clear();
    return true;
}

const Employee* DirectoryService::searchById(const std::string& employeeId) const {
    return hashTable_.search(employeeId);
}

void DirectoryService::searchByName(const std::string& name, std::ostream& os) const {
    nameTree_.searchByName(name, os);
}

void DirectoryService::searchByDepartment(const std::string& department, std::ostream& os) const {
    deptDir_.displayDepartment(department, os);
}

void DirectoryService::displaySortedById(std::ostream& os) const {
    idTree_.inorder(os);
}

void DirectoryService::displaySortedByName(std::ostream& os) const {
    nameTree_.inorder(os);
}

void DirectoryService::displayHierarchy(std::ostream& os) const {
    orgTree_.displayHierarchy(os);
}

void DirectoryService::displayManagerChain(const std::string& employeeId, std::ostream& os) const {
    orgTree_.displayManagerChain(employeeId, os);
}

void DirectoryService::displayDirectReports(const std::string& managerId, std::ostream& os) const {
    orgTree_.displayDirectReports(managerId, os);
}

void DirectoryService::displayAllDepartments(std::ostream& os) const {
    deptDir_.displayAllDepartments(os);
}

void DirectoryService::findHighestPaidInAVL(
    const AVLNode* node,
    std::optional<Employee>& best) const {
    if (node == nullptr) {
        return;
    }

    if (!best.has_value() || node->data.salary > best->salary) {
        best = node->data;
    }

    findHighestPaidInAVL(node->left, best);
    findHighestPaidInAVL(node->right, best);
}

std::optional<Employee> DirectoryService::getHighestPaidEmployee() const {
    std::optional<Employee> best = std::nullopt;
    findHighestPaidInAVL(idTree_.root(), best);
    return best;
}

void DirectoryService::displayHighestPaidPerDepartment(std::ostream& os) const {
    deptDir_.displayHighestPaidPerDepartment(os);
}

std::size_t DirectoryService::getDepartmentEmployeeCount(const std::string& department) const {
    return deptDir_.countInDepartment(department);
}

double DirectoryService::getDepartmentTotalSalary(const std::string& department) const {
    const SinglyLinkedList* list = deptDir_.getDepartmentList(department);
    if (list == nullptr) {
        return 0.0;
    }

    double total = 0.0;
    const ListNode* current = list->head();
    while (current != nullptr) {
        total += current->data.salary;
        current = current->next;
    }
    return total;
}

double DirectoryService::getDepartmentAverageSalary(const std::string& department) const {
    const std::size_t count = deptDir_.countInDepartment(department);
    if (count == 0) {
        return 0.0;
    }
    return getDepartmentTotalSalary(department) / static_cast<double>(count);
}

std::size_t DirectoryService::getTotalEmployeeCount() const {
    return hashTable_.size();
}

const std::string& DirectoryService::getLastError() const {
    return lastError_;
}

const HashTable& DirectoryService::getHashTable() const {
    return hashTable_;
}

const OrgBinaryTree& DirectoryService::getOrgTree() const {
    return orgTree_;
}

const AVLTree& DirectoryService::getIdTree() const {
    return idTree_;
}

const AVLTree& DirectoryService::getNameTree() const {
    return nameTree_;
}

const DepartmentDirectory& DirectoryService::getDepartmentDirectory() const {
    return deptDir_;
}
