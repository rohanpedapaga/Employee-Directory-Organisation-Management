#include "ds/SinglyLinkedList.hpp"

#include <cassert>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

namespace {

Employee makeEmp(
    const std::string& id,
    const std::string& name,
    const std::string& dept,
    double salary = 95000.0) {
    return Employee{id, name, dept, "Specialist", salary, std::nullopt};
}

} // namespace

int main() {
    // 1. Empty list checks
    SinglyLinkedList list;
    assert(list.empty());
    assert(list.count() == 0);
    assert(list.searchById("E001") == nullptr);
    assert(!list.removeById("E001"));

    std::ostringstream emptyListOut;
    list.display(emptyListOut);
    assert(emptyListOut.str().find("[Empty list]") != std::string::npos);

    // 2. Insert employees
    assert(list.insert(makeEmp("E001", "Alice", "Engineering")));
    assert(list.insert(makeEmp("E002", "Bob", "Engineering")));
    assert(list.insert(makeEmp("E003", "Charlie", "Engineering")));
    assert(list.insert(makeEmp("E004", "Diana", "Engineering")));
    assert(list.count() == 4);

    // 3. Prevent duplicate insertion
    assert(!list.insert(makeEmp("E002", "Bob Duplicate", "Engineering")));
    assert(list.count() == 4);

    // 4. Search existing and missing employee
    assert(list.searchById("E003") != nullptr && list.searchById("E003")->name == "Charlie");
    assert(list.searchById("E999") == nullptr);

    // 5. Delete head node (E001)
    assert(list.removeById("E001"));
    assert(list.searchById("E001") == nullptr);
    assert(list.count() == 3);
    assert(list.head()->data.employeeId == "E002");

    // 6. Delete middle node (E003)
    assert(list.removeById("E003"));
    assert(list.searchById("E003") == nullptr);
    assert(list.count() == 2);

    // 7. Delete last node (E004)
    assert(list.removeById("E004"));
    assert(list.searchById("E004") == nullptr);
    assert(list.count() == 1);

    // Delete remaining node (E002)
    assert(list.removeById("E002"));
    assert(list.empty());
    assert(list.head() == nullptr);

    // 8. DepartmentDirectory tests
    DepartmentDirectory dir;
    assert(dir.empty());

    assert(dir.insertEmployee(makeEmp("E101", "Alice", "Engineering", 120000.0)));
    assert(dir.insertEmployee(makeEmp("E102", "Bob", "Engineering", 110000.0)));
    assert(dir.insertEmployee(makeEmp("E201", "Charlie", "HR", 85000.0)));

    // Duplicate ID across departments rejected
    assert(!dir.insertEmployee(makeEmp("E101", "Alice Clone", "HR", 90000.0)));

    // Count employees per department
    assert(dir.countInDepartment("Engineering") == 2);
    assert(dir.countInDepartment("HR") == 1);
    assert(dir.countInDepartment("Finance") == 0);

    // 9. Transfer employee between departments (E102: Engineering -> HR)
    assert(dir.transferEmployee("E102", "HR"));
    assert(dir.countInDepartment("Engineering") == 1);
    assert(dir.countInDepartment("HR") == 2);
    Employee* moved = dir.searchEmployeeById("E102");
    assert(moved != nullptr && moved->department == "HR");

    // Transfer E201 & E102 out of HR or delete E201 & E102 to test empty department handling
    assert(dir.deleteEmployeeById("E201"));
    assert(dir.deleteEmployeeById("E102"));
    assert(dir.countInDepartment("HR") == 0);

    // 10. Handle empty department & missing department display
    std::ostringstream hrEmptyOut;
    dir.displayDepartment("HR", hrEmptyOut);
    assert(hrEmptyOut.str().find("[Empty department]") != std::string::npos);

    std::ostringstream missingDeptOut;
    dir.displayDepartment("Marketing", missingDeptOut);
    assert(missingDeptOut.str().find("not found") != std::string::npos);

    // 11. Display all department-wise records
    std::cout << "Department-wise employee lists:\n";
    dir.displayAllDepartments(std::cout);
    std::cout << "\nAll SinglyLinkedList & DepartmentDirectory tests passed successfully!" << std::endl;

    return 0;
}
