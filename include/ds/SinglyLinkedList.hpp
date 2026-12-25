#ifndef SINGLY_LINKED_LIST_HPP
#define SINGLY_LINKED_LIST_HPP

#include "models/Employee.hpp"

#include <cstddef>
#include <iostream>
#include <string>

struct ListNode {
    Employee data;
    ListNode* next;

    explicit ListNode(const Employee& emp)
        : data(emp), next(nullptr) {}
};

class SinglyLinkedList {
public:
    SinglyLinkedList();
    ~SinglyLinkedList();

    SinglyLinkedList(const SinglyLinkedList&) = delete;
    SinglyLinkedList& operator=(const SinglyLinkedList&) = delete;

    bool insert(const Employee& employee);
    bool removeById(const std::string& employeeId);
    Employee* searchById(const std::string& employeeId);
    const Employee* searchById(const std::string& employeeId) const;
    bool update(const Employee& employee);

    void display(std::ostream& os = std::cout) const;
    void clear();

    std::size_t count() const;
    bool empty() const;
    const ListNode* head() const;

private:
    ListNode* head_;
    std::size_t count_;
};

class DepartmentDirectory {
public:
    DepartmentDirectory();
    ~DepartmentDirectory();

    DepartmentDirectory(const DepartmentDirectory&) = delete;
    DepartmentDirectory& operator=(const DepartmentDirectory&) = delete;

    bool insertEmployee(const Employee& employee);
    bool deleteEmployeeById(const std::string& employeeId);
    Employee* searchEmployeeById(const std::string& employeeId);
    const Employee* searchEmployeeById(const std::string& employeeId) const;

    bool transferEmployee(const std::string& employeeId, const std::string& newDepartment);

    std::size_t countInDepartment(const std::string& department) const;
    const SinglyLinkedList* getDepartmentList(const std::string& department) const;
    void displayDepartment(const std::string& department, std::ostream& os = std::cout) const;
    void displayAllDepartments(std::ostream& os = std::cout) const;
    void displayHighestPaidPerDepartment(std::ostream& os = std::cout) const;

    void clear();
    bool empty() const;
    std::size_t departmentCount() const;

private:
    struct DepartmentNode {
        std::string departmentName;
        SinglyLinkedList employees;
        DepartmentNode* next;

        explicit DepartmentNode(const std::string& name)
            : departmentName(name), next(nullptr) {}
    };

    DepartmentNode* findDepartment(const std::string& department) const;
    DepartmentNode* getOrCreateDepartment(const std::string& department);

    DepartmentNode* head_;
    std::size_t departmentCount_;
};

#endif // SINGLY_LINKED_LIST_HPP
