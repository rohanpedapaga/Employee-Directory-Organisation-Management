#include "service/DirectoryService.hpp"

#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

namespace {

bool approxEqual(double a, double b, double eps = 1e-6) {
    return std::fabs(a - b) < eps;
}

void verifySynchronization(const DirectoryService& service, std::size_t expectedCount) {
    assert(service.getTotalEmployeeCount() == expectedCount);
    assert(service.getHashTable().size() == expectedCount);
    assert(service.getOrgTree().size() == expectedCount);
    assert(service.getIdTree().size() == expectedCount);
    assert(service.getNameTree().size() == expectedCount);
    assert(service.getIdTree().isBalanced());
    assert(service.getNameTree().isBalanced());
}

} // namespace

int main() {
    const std::string testDbPath = "data/test_directory_service.db";
    std::error_code ec;
    std::filesystem::remove(testDbPath, ec);

    // 1. Database initialization on empty DB
    {
        DirectoryService service(testDbPath);
        assert(service.initialize());
        verifySynchronization(service, 0);
        assert(!service.getHighestPaidEmployee().has_value());
        assert(service.getDepartmentEmployeeCount("Engineering") == 0);
        assert(approxEqual(service.getDepartmentTotalSalary("Engineering"), 0.0));
        assert(approxEqual(service.getDepartmentAverageSalary("Engineering"), 0.0));

        // 2. Adding employees
        assert(service.addEmployee({"E001", "Alice", "Executive", "CEO", 250000.0, std::nullopt}));
        assert(service.addEmployee({"E002", "Bob", "Engineering", "VP Engineering", 180000.0, "E001"}));
        assert(service.addEmployee({"E003", "Charlie", "Engineering", "Senior Dev", 120000.0, "E002"}));
        assert(service.addEmployee({"E004", "Diana", "HR", "HR Lead", 110000.0, "E001"}));
        verifySynchronization(service, 4);

        // 3. Duplicate employee rejection & invalid manager rejection
        assert(!service.addEmployee({"E001", "Alice Clone", "Executive", "CEO", 100000.0, std::nullopt}));
        assert(!service.addEmployee({"E099", "Orphan", "HR", "Specialist", 50000.0, "NON_EXISTENT"}));
        verifySynchronization(service, 4);

        // 4. Searching employees (ID, Name, Department)
        const Employee* found = service.searchById("E003");
        assert(found != nullptr && found->name == "Charlie");
        assert(service.searchById("E999") == nullptr);

        std::ostringstream nameOut;
        service.searchByName("Charlie", nameOut);
        assert(nameOut.str().find("E003 | Charlie") != std::string::npos);

        std::ostringstream deptOut;
        service.searchByDepartment("Engineering", deptOut);
        assert(deptOut.str().find("E002 | Bob") != std::string::npos);
        assert(deptOut.str().find("E003 | Charlie") != std::string::npos);

        // 5. Updating employee information & department transfer
        assert(service.updateEmployee("E003", "Charles", "Product", "Product Manager", 140000.0));
        const Employee* updated = service.searchById("E003");
        assert(updated != nullptr && updated->name == "Charles" && updated->department == "Product");
        assert(service.getDepartmentEmployeeCount("Engineering") == 1);
        assert(service.getDepartmentEmployeeCount("Product") == 1);
        assert(service.getNameTree().searchById("E003")->name == "Charles");
        assert(service.getOrgTree().searchById("E003")->name == "Charles");
        verifySynchronization(service, 4);

        // 6. Manager assignment & circular relationship prevention
        assert(service.addEmployee({"E005", "Evan", "Engineering", "Developer", 100000.0, "E002"}));
        verifySynchronization(service, 5);

        // Circular: E001 (CEO) cannot report to E005 (descendant)
        assert(!service.assignManager("E001", "E005"));
        // Self-management rejected
        assert(!service.assignManager("E002", "E002"));
        // Valid reassignment: E005 reports to E004
        assert(service.assignManager("E005", "E004"));
        assert(service.searchById("E005")->managerId.value() == "E004");
        assert(service.getOrgTree().searchById("E005")->parent->employeeId == "E004");

        // 7. Department statistics & highest-paid employee
        assert(service.getDepartmentEmployeeCount("Engineering") == 2); // E002, E005
        assert(approxEqual(service.getDepartmentTotalSalary("Engineering"), 280000.0));
        assert(approxEqual(service.getDepartmentAverageSalary("Engineering"), 140000.0));

        auto highest = service.getHighestPaidEmployee();
        assert(highest.has_value() && highest->employeeId == "E001");
        assert(approxEqual(highest->salary, 250000.0));

        // 8. Employee deletion (safe reporting relationship enforcement)
        // E004 has direct report E005 -> deleting without reassignment must fail
        assert(!service.deleteEmployee("E004"));
        verifySynchronization(service, 5);

        // Delete E004 with reassignment to E002
        assert(service.deleteEmployee("E004", "E002"));
        assert(service.searchById("E004") == nullptr);
        assert(service.searchById("E005")->managerId.value() == "E002");
        assert(service.getOrgTree().searchById("E005")->parent->employeeId == "E002");
        verifySynchronization(service, 4);
    }

    // 9. Persistence after application restart (new DirectoryService instance loading existing DB)
    {
        DirectoryService restartedService(testDbPath);
        assert(restartedService.initialize());
        verifySynchronization(restartedService, 4);

        const Employee* charles = restartedService.searchById("E003");
        assert(charles != nullptr);
        assert(charles->name == "Charles");
        assert(charles->department == "Product");
        assert(approxEqual(charles->salary, 140000.0));

        const Employee* evan = restartedService.searchById("E005");
        assert(evan != nullptr);
        assert(evan->managerId.has_value() && *evan->managerId == "E002");

        std::cout << "Persisted hierarchy on restart:\n";
        restartedService.displayHierarchy(std::cout);
    }

    std::filesystem::remove(testDbPath, ec);
    std::cout << "\nAll DirectoryService tests passed successfully!" << std::endl;
    return 0;
}
