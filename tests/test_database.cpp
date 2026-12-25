#include "db/DatabaseManager.hpp"

#include <cassert>
#include <iostream>
#include <optional>
#include <vector>

int main() {
    DatabaseManager db("data/employees.db");

    assert(db.open() && "Failed to open data/employees.db");
    assert(db.createEmployeesTable() && "Failed to create employees table");

    // Clean up any leftover test records from previous runs
    db.deleteEmployee("TEST_E002");
    db.deleteEmployee("TEST_E001");

    Employee ceo{
        "TEST_E001",
        "Alice Johnson",
        "Executive",
        "Chief Executive Officer",
        250000.0,
        std::nullopt
    };
    assert(db.insertEmployee(ceo) && "Failed to insert CEO");

    Employee dev{
        "TEST_E002",
        "Bob Smith",
        "Engineering",
        "Senior Engineer",
        140000.0,
        "TEST_E001"
    };
    assert(db.insertEmployee(dev) && "Failed to insert subordinate");

    // Foreign key constraint check: invalid manager_id must fail
    Employee invalidEmp{
        "TEST_E999",
        "Invalid User",
        "Engineering",
        "Engineer",
        90000.0,
        "NON_EXISTENT_MGR"
    };
    assert(!db.insertEmployee(invalidEmp) && "Foreign key constraint did not reject invalid manager_id");

    // Search by ID
    auto fetched = db.getEmployeeById("TEST_E002");
    assert(fetched.has_value());
    assert(fetched->name == "Bob Smith");
    assert(fetched->managerId.has_value() && *fetched->managerId == "TEST_E001");

    // Search by Name
    auto byName = db.searchEmployeesByName("bob");
    assert(!byName.empty());

    // Search by Department
    auto byDept = db.searchEmployeesByDepartment("engineering");
    assert(!byDept.empty());

    // Retrieve all
    auto all = db.getAllEmployees();
    assert(all.size() >= 2);

    // Update employee
    dev.salary = 155000.0;
    dev.designation = "Staff Engineer";
    assert(db.updateEmployee(dev) && "Failed to update employee");
    auto updated = db.getEmployeeById("TEST_E002");
    assert(updated.has_value());
    assert(updated->salary == 155000.0);
    assert(updated->designation == "Staff Engineer");

    // Delete employees
    assert(db.deleteEmployee("TEST_E002") && "Failed to delete TEST_E002");
    assert(db.deleteEmployee("TEST_E001") && "Failed to delete TEST_E001");
    assert(!db.getEmployeeById("TEST_E002").has_value());

    db.close();
    std::cout << "SQLite DatabaseManager connectivity & CRUD test passed successfully!" << std::endl;
    return 0;
}
