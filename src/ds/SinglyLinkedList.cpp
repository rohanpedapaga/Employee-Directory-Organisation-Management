#include "ds/SinglyLinkedList.hpp"

#include <iomanip>

SinglyLinkedList::SinglyLinkedList()
    : head_(nullptr), count_(0) {}

SinglyLinkedList::~SinglyLinkedList() {
    clear();
}

bool SinglyLinkedList::insert(const Employee& employee) {
    if (searchById(employee.employeeId) != nullptr) {
        return false; // Prevent duplicate employee IDs in the list.
    }

    ListNode* newNode = new ListNode(employee);
    if (head_ == nullptr) {
        head_ = newNode;
    } else {
        ListNode* current = head_;
        while (current->next != nullptr) {
            current = current->next;
        }
        current->next = newNode;
    }

    ++count_;
    return true;
}

bool SinglyLinkedList::removeById(const std::string& employeeId) {
    if (head_ == nullptr) {
        return false;
    }

    // Case 1: Deleting the head node.
    if (head_->data.employeeId == employeeId) {
        ListNode* toDelete = head_;
        head_ = head_->next;
        delete toDelete;
        --count_;
        return true;
    }

    // Case 2: Deleting a middle or last node.
    ListNode* prev = head_;
    ListNode* current = head_->next;
    while (current != nullptr) {
        if (current->data.employeeId == employeeId) {
            prev->next = current->next;
            delete current;
            --count_;
            return true;
        }
        prev = current;
        current = current->next;
    }

    return false;
}

Employee* SinglyLinkedList::searchById(const std::string& employeeId) {
    ListNode* current = head_;
    while (current != nullptr) {
        if (current->data.employeeId == employeeId) {
            return &current->data;
        }
        current = current->next;
    }
    return nullptr;
}

const Employee* SinglyLinkedList::searchById(const std::string& employeeId) const {
    const ListNode* current = head_;
    while (current != nullptr) {
        if (current->data.employeeId == employeeId) {
            return &current->data;
        }
        current = current->next;
    }
    return nullptr;
}

bool SinglyLinkedList::update(const Employee& employee) {
    Employee* existing = searchById(employee.employeeId);
    if (existing == nullptr) {
        return false;
    }
    *existing = employee;
    return true;
}

void SinglyLinkedList::display(std::ostream& os) const {
    if (head_ == nullptr) {
        os << "  [Empty list]\n";
        return;
    }

    const ListNode* current = head_;
    while (current != nullptr) {
        os << "  - " << current->data.employeeId
           << " | " << current->data.name
           << " | " << current->data.designation
           << " | Salary: " << std::fixed << std::setprecision(2) << current->data.salary
           << '\n';
        current = current->next;
    }
}

void SinglyLinkedList::clear() {
    ListNode* current = head_;
    while (current != nullptr) {
        ListNode* nextNode = current->next;
        delete current;
        current = nextNode;
    }
    head_ = nullptr;
    count_ = 0;
}

std::size_t SinglyLinkedList::count() const {
    return count_;
}

bool SinglyLinkedList::empty() const {
    return count_ == 0;
}

const ListNode* SinglyLinkedList::head() const {
    return head_;
}

// ============================================================================
// DepartmentDirectory implementation
// ============================================================================

DepartmentDirectory::DepartmentDirectory()
    : head_(nullptr), departmentCount_(0) {}

DepartmentDirectory::~DepartmentDirectory() {
    clear();
}

DepartmentDirectory::DepartmentNode* DepartmentDirectory::findDepartment(
    const std::string& department) const {
    DepartmentNode* current = head_;
    while (current != nullptr) {
        if (current->departmentName == department) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

DepartmentDirectory::DepartmentNode* DepartmentDirectory::getOrCreateDepartment(
    const std::string& department) {
    DepartmentNode* existing = findDepartment(department);
    if (existing != nullptr) {
        return existing;
    }

    DepartmentNode* newDept = new DepartmentNode(department);
    if (head_ == nullptr) {
        head_ = newDept;
    } else {
        DepartmentNode* tail = head_;
        while (tail->next != nullptr) {
            tail = tail->next;
        }
        tail->next = newDept;
    }

    ++departmentCount_;
    return newDept;
}

bool DepartmentDirectory::insertEmployee(const Employee& employee) {
    if (employee.department.empty() || searchEmployeeById(employee.employeeId) != nullptr) {
        return false;
    }

    DepartmentNode* deptNode = getOrCreateDepartment(employee.department);
    return deptNode->employees.insert(employee);
}

bool DepartmentDirectory::deleteEmployeeById(const std::string& employeeId) {
    DepartmentNode* current = head_;
    while (current != nullptr) {
        if (current->employees.removeById(employeeId)) {
            return true;
        }
        current = current->next;
    }
    return false;
}

Employee* DepartmentDirectory::searchEmployeeById(const std::string& employeeId) {
    DepartmentNode* current = head_;
    while (current != nullptr) {
        Employee* found = current->employees.searchById(employeeId);
        if (found != nullptr) {
            return found;
        }
        current = current->next;
    }
    return nullptr;
}

const Employee* DepartmentDirectory::searchEmployeeById(const std::string& employeeId) const {
    const DepartmentNode* current = head_;
    while (current != nullptr) {
        const Employee* found = current->employees.searchById(employeeId);
        if (found != nullptr) {
            return found;
        }
        current = current->next;
    }
    return nullptr;
}

bool DepartmentDirectory::transferEmployee(
    const std::string& employeeId,
    const std::string& newDepartment) {
    if (newDepartment.empty()) {
        return false;
    }

    DepartmentNode* sourceDept = head_;
    Employee* existing = nullptr;
    while (sourceDept != nullptr) {
        existing = sourceDept->employees.searchById(employeeId);
        if (existing != nullptr) {
            break;
        }
        sourceDept = sourceDept->next;
    }

    if (sourceDept == nullptr || existing == nullptr) {
        return false; // Employee not found.
    }

    if (sourceDept->departmentName == newDepartment) {
        return true; // Already in target department.
    }

    Employee movedEmployee = *existing;
    movedEmployee.department = newDepartment;

    if (!sourceDept->employees.removeById(employeeId)) {
        return false;
    }

    DepartmentNode* targetDept = getOrCreateDepartment(newDepartment);
    return targetDept->employees.insert(movedEmployee);
}

std::size_t DepartmentDirectory::countInDepartment(const std::string& department) const {
    const DepartmentNode* deptNode = findDepartment(department);
    if (deptNode == nullptr) {
        return 0;
    }
    return deptNode->employees.count();
}

const SinglyLinkedList* DepartmentDirectory::getDepartmentList(
    const std::string& department) const {
    const DepartmentNode* deptNode = findDepartment(department);
    if (deptNode == nullptr) {
        return nullptr;
    }
    return &deptNode->employees;
}

void DepartmentDirectory::displayDepartment(
    const std::string& department,
    std::ostream& os) const {
    const DepartmentNode* deptNode = findDepartment(department);
    if (deptNode == nullptr) {
        os << "Department '" << department << "' not found.\n";
        return;
    }

    os << "Department: " << deptNode->departmentName
       << " (Count: " << deptNode->employees.count() << ")\n";
    if (deptNode->employees.empty()) {
        os << "  [Empty department]\n";
        return;
    }
    deptNode->employees.display(os);
}

void DepartmentDirectory::displayAllDepartments(std::ostream& os) const {
    if (head_ == nullptr) {
        os << "[No departments]\n";
        return;
    }

    const DepartmentNode* current = head_;
    while (current != nullptr) {
        os << "Department: " << current->departmentName
           << " (Count: " << current->employees.count() << ")\n";
        if (current->employees.empty()) {
            os << "  [Empty department]\n";
        } else {
            current->employees.display(os);
        }
        current = current->next;
    }
}

void DepartmentDirectory::displayHighestPaidPerDepartment(std::ostream& os) const {
    if (head_ == nullptr) {
        os << "[No departments]\n";
        return;
    }

    const DepartmentNode* dept = head_;
    while (dept != nullptr) {
        os << "Department: " << dept->departmentName << " -> ";
        const ListNode* node = dept->employees.head();
        if (node == nullptr) {
            os << "[Empty department]\n";
            dept = dept->next;
            continue;
        }

        const Employee* highest = &node->data;
        node = node->next;
        while (node != nullptr) {
            if (node->data.salary > highest->salary) {
                highest = &node->data;
            }
            node = node->next;
        }

        os << highest->employeeId << " | " << highest->name
           << " | " << highest->designation
           << " | Salary: " << std::fixed << std::setprecision(2) << highest->salary << '\n';
        dept = dept->next;
    }
}

void DepartmentDirectory::clear() {
    DepartmentNode* current = head_;
    while (current != nullptr) {
        DepartmentNode* nextDept = current->next;
        delete current;
        current = nextDept;
    }
    head_ = nullptr;
    departmentCount_ = 0;
}

bool DepartmentDirectory::empty() const {
    return departmentCount_ == 0;
}

std::size_t DepartmentDirectory::departmentCount() const {
    return departmentCount_;
}
