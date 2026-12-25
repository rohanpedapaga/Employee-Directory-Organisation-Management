#ifndef DIRECTORY_SERVICE_HPP
#define DIRECTORY_SERVICE_HPP

#include "db/DatabaseManager.hpp"
#include "ds/AVLTree.hpp"
#include "ds/HashTable.hpp"
#include "ds/OrgBinaryTree.hpp"
#include "ds/SinglyLinkedList.hpp"
#include "models/Employee.hpp"

#include <cstddef>
#include <iostream>
#include <optional>
#include <string>

class DirectoryService {
public:
    explicit DirectoryService(const std::string& dbPath = "data/employees.db");

    DirectoryService(const DirectoryService&) = delete;
    DirectoryService& operator=(const DirectoryService&) = delete;

    bool initialize();
    bool rebuildFromDatabase();

    bool addEmployee(const Employee& employee);
    bool updateEmployee(
        const std::string& employeeId,
        const std::string& newName,
        const std::string& newDepartment,
        const std::string& newDesignation,
        double newSalary);
    bool deleteEmployee(
        const std::string& employeeId,
        const std::optional<std::string>& reassignReportsToId = std::nullopt);
    bool assignManager(
        const std::string& employeeId,
        const std::optional<std::string>& managerId);

    const Employee* searchById(const std::string& employeeId) const;
    void searchByName(const std::string& name, std::ostream& os = std::cout) const;
    void searchByDepartment(const std::string& department, std::ostream& os = std::cout) const;

    void displaySortedById(std::ostream& os = std::cout) const;
    void displaySortedByName(std::ostream& os = std::cout) const;
    void displayHierarchy(std::ostream& os = std::cout) const;
    void displayManagerChain(const std::string& employeeId, std::ostream& os = std::cout) const;
    void displayDirectReports(const std::string& managerId, std::ostream& os = std::cout) const;
    void displayAllDepartments(std::ostream& os = std::cout) const;

    std::optional<Employee> getHighestPaidEmployee() const;
    void displayHighestPaidPerDepartment(std::ostream& os = std::cout) const;
    std::size_t getDepartmentEmployeeCount(const std::string& department) const;
    double getDepartmentTotalSalary(const std::string& department) const;
    double getDepartmentAverageSalary(const std::string& department) const;

    std::size_t getTotalEmployeeCount() const;
    const std::string& getLastError() const;

    const HashTable& getHashTable() const;
    const OrgBinaryTree& getOrgTree() const;
    const AVLTree& getIdTree() const;
    const AVLTree& getNameTree() const;
    const DepartmentDirectory& getDepartmentDirectory() const;

private:
    void clearAllDataStructures();
    bool wouldCreateCycle(const std::string& employeeId, const std::string& managerId) const;
    bool isOrgDescendant(const OrgNode* ancestor, const OrgNode* target) const;
    bool updateEmployeeManagerInMemory(
        const std::string& employeeId,
        const std::optional<std::string>& newManagerId);
    void findHighestPaidInAVL(const AVLNode* node, std::optional<Employee>& best) const;

    DatabaseManager db_;
    HashTable hashTable_;
    OrgBinaryTree orgTree_;
    AVLTree idTree_;
    AVLTree nameTree_;
    DepartmentDirectory deptDir_;
    std::string lastError_;
};

#endif // DIRECTORY_SERVICE_HPP
