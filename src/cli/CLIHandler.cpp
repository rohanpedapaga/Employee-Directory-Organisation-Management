#include "cli/CLIHandler.hpp"

#include <cctype>
#include <iomanip>
#include <iostream>

namespace {

bool equalsIgnoreCase(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) !=
            std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

} // namespace

CLIHandler::CLIHandler(DirectoryService& service)
    : service_(service) {}

void CLIHandler::run() {
    bool running = true;
    while (running) {
        printMainMenu();
        const int choice = readMenuChoice(1, 7);
        if (choice == -1) {
            break;
        }

        switch (choice) {
            case 1:
                handleEmployeeManagementMenu();
                break;
            case 2:
                handleEmployeeSearchMenu();
                break;
            case 3:
                handleSortedDirectoryMenu();
                break;
            case 4:
                handleOrganisationHierarchyMenu();
                break;
            case 5:
                handleDepartmentManagementMenu();
                break;
            case 6:
                handleAnalyticsMenu();
                break;
            case 7:
                running = false;
                std::cout << "Exiting Employee Directory System. Goodbye!\n";
                break;
            default:
                break;
        }
    }
}

void CLIHandler::printMainMenu() const {
    std::cout << "\n====================================================\n"
              << "  Employee Directory & Organisation Hierarchy (Grp 7)\n"
              << "  Total Employees: " << service_.getTotalEmployeeCount() << "\n"
              << "====================================================\n"
              << "1. Employee Management\n"
              << "2. Employee Search\n"
              << "3. Sorted Employee Directory\n"
              << "4. Organisation Hierarchy\n"
              << "5. Department Management\n"
              << "6. Salary and Department Analytics\n"
              << "7. Exit\n";
}

// ============================================================================
// 1. Employee Management
// ============================================================================

void CLIHandler::handleEmployeeManagementMenu() {
    while (true) {
        std::cout << "\n--- Employee Management ---\n"
                  << "1. Add Employee\n"
                  << "2. Update Employee\n"
                  << "3. Delete Employee\n"
                  << "4. Display Employee Details\n"
                  << "0. Back to Main Menu\n";

        const int choice = readMenuChoice(0, 4);
        if (choice <= 0) {
            return;
        }

        switch (choice) {
            case 1:
                handleAddEmployee();
                break;
            case 2:
                handleUpdateEmployee();
                break;
            case 3:
                handleDeleteEmployee();
                break;
            case 4:
                handleDisplayEmployeeDetails();
                break;
            default:
                break;
        }
    }
}

void CLIHandler::handleAddEmployee() {
    auto id = readValidEmployeeId("Enter Employee ID (e.g., E001): ");
    if (!id.has_value()) return;

    if (service_.searchById(*id) != nullptr) {
        std::cout << "Error: Duplicate Employee ID '" << *id << "'.\n";
        return;
    }

    auto name = readValidName("Enter Name (in double quotes, e.g., \"Rohan Kumar\"): ");
    if (!name.has_value()) return;

    auto dept = readValidDepartment("Enter Department (in double quotes, e.g., \"Engineering\"): ");
    if (!dept.has_value()) return;

    auto desig = readValidDesignation("Enter Designation (in double quotes, e.g., \"Software Developer\"): ");
    if (!desig.has_value()) return;

    auto salary = readValidSalary("Enter Salary: ");
    if (!salary.has_value()) return;

    std::optional<std::string> managerId = std::nullopt;
    if (!readOptionalManagerId(
            "Enter Manager ID (leave blank or enter 'None' for no manager): ",
            *id,
            true,
            managerId)) {
        return;
    }

    Employee emp{*id, *name, *dept, *desig, *salary, managerId};
    if (service_.addEmployee(emp)) {
        std::cout << "Employee '" << emp.employeeId << "' added successfully.\n";
    } else {
        std::cout << "Error: " << service_.getLastError() << '\n';
    }
}

void CLIHandler::handleUpdateEmployee() {
    if (service_.getTotalEmployeeCount() == 0) {
        std::cout << "Directory is empty. No employees to update.\n";
        return;
    }

    auto id = readValidEmployeeId("Enter Employee ID to update (e.g., E001): ");
    if (!id.has_value()) return;

    const Employee* existing = service_.searchById(*id);
    if (existing == nullptr) {
        std::cout << "Error: Employee '" << *id << "' not found.\n";
        return;
    }

    std::cout << "Current details:\n" << formatEmployee(*existing) << "\n\n";

    auto name = readValidName("Enter New Name (in double quotes, e.g., \"Rohan Kumar\"): ");
    if (!name.has_value()) return;

    auto dept = readValidDepartment("Enter New Department (in double quotes, e.g., \"Engineering\"): ");
    if (!dept.has_value()) return;

    auto desig = readValidDesignation("Enter New Designation (in double quotes, e.g., \"Software Developer\"): ");
    if (!desig.has_value()) return;

    auto salary = readValidSalary("Enter New Salary: ");
    if (!salary.has_value()) return;

    if (service_.updateEmployee(*id, *name, *dept, *desig, *salary)) {
        std::cout << "Employee '" << *id << "' updated successfully.\n";
    } else {
        std::cout << "Error: " << service_.getLastError() << '\n';
    }
}

void CLIHandler::handleDeleteEmployee() {
    if (service_.getTotalEmployeeCount() == 0) {
        std::cout << "Directory is empty. No employees to delete.\n";
        return;
    }

    auto id = readValidEmployeeId("Enter Employee ID to delete (e.g., E001): ");
    if (!id.has_value()) return;

    if (service_.searchById(*id) == nullptr) {
        std::cout << "Error: Employee '" << *id << "' not found.\n";
        return;
    }

    const OrgNode* node = service_.getOrgTree().searchById(*id);
    std::optional<std::string> reassignId = std::nullopt;

    if (node != nullptr && node->firstChild != nullptr) {
        std::cout << "Employee '" << *id << "' manages direct reports:\n";
        service_.displayDirectReports(*id, std::cout);
        auto target = readValidEmployeeId(
            "Enter replacement Manager ID to reassign direct reports: ");
        if (!target.has_value()) return;
        reassignId = *target;
    }

    if (service_.deleteEmployee(*id, reassignId)) {
        std::cout << "Employee '" << *id << "' deleted successfully.\n";
    } else {
        std::cout << "Error: " << service_.getLastError() << '\n';
    }
}

void CLIHandler::handleDisplayEmployeeDetails() const {
    if (service_.getTotalEmployeeCount() == 0) {
        std::cout << "Directory is empty.\n";
        return;
    }
    handleSearchById();
}

// ============================================================================
// 2. Employee Search
// ============================================================================

void CLIHandler::handleEmployeeSearchMenu() const {
    while (true) {
        std::cout << "\n--- Employee Search ---\n"
                  << "1. Search by Employee ID\n"
                  << "2. Search by Employee Name\n"
                  << "3. Search by Department\n"
                  << "0. Back to Main Menu\n";

        const int choice = readMenuChoice(0, 3);
        if (choice <= 0) {
            return;
        }

        switch (choice) {
            case 1:
                handleSearchById();
                break;
            case 2:
                handleSearchByName();
                break;
            case 3:
                handleSearchByDepartment();
                break;
            default:
                break;
        }
    }
}

void CLIHandler::handleSearchById() const {
    if (service_.getTotalEmployeeCount() == 0) {
        std::cout << "Directory is empty.\n";
        return;
    }

    auto id = readValidEmployeeId("Enter Employee ID (e.g., E001): ");
    if (!id.has_value()) return;

    const Employee* emp = service_.searchById(*id);
    if (emp == nullptr) {
        std::cout << "Employee '" << *id << "' not found.\n";
        return;
    }
    printEmployee(*emp, std::cout);
}

void CLIHandler::handleSearchByName() const {
    if (service_.getTotalEmployeeCount() == 0) {
        std::cout << "Directory is empty.\n";
        return;
    }

    auto name = readValidName("Enter Employee Name (in double quotes, e.g., \"Rohan\"): ");
    if (!name.has_value()) return;

    service_.searchByName(*name, std::cout);
}

void CLIHandler::handleSearchByDepartment() const {
    if (service_.getTotalEmployeeCount() == 0) {
        std::cout << "Directory is empty.\n";
        return;
    }

    auto dept = readValidDepartment("Enter Department Name (in double quotes, e.g., \"Engineering\"): ");
    if (!dept.has_value()) return;

    service_.searchByDepartment(*dept, std::cout);
}

// ============================================================================
// 3. Sorted Employee Directory
// ============================================================================

void CLIHandler::handleSortedDirectoryMenu() const {
    while (true) {
        std::cout << "\n--- Sorted Employee Directory ---\n"
                  << "1. Display Employees Sorted by ID (AVL Tree)\n"
                  << "2. Display Employees Sorted by Name (AVL Tree)\n"
                  << "0. Back to Main Menu\n";

        const int choice = readMenuChoice(0, 2);
        if (choice <= 0) {
            return;
        }

        if (service_.getTotalEmployeeCount() == 0) {
            std::cout << "Directory is empty.\n";
            continue;
        }

        if (choice == 1) {
            std::cout << "\n[Employees Sorted by ID]\n";
            service_.displaySortedById(std::cout);
        } else if (choice == 2) {
            std::cout << "\n[Employees Sorted by Name]\n";
            service_.displaySortedByName(std::cout);
        }
    }
}

// ============================================================================
// 4. Organisation Hierarchy
// ============================================================================

void CLIHandler::handleOrganisationHierarchyMenu() {
    while (true) {
        std::cout << "\n--- Organisation Hierarchy ---\n"
                  << "1. Assign Manager\n"
                  << "2. Change Manager\n"
                  << "3. Display Complete Organisation Hierarchy\n"
                  << "4. Display Direct Reports\n"
                  << "5. Display All Descendants\n"
                  << "6. Display Manager Chain\n"
                  << "0. Back to Main Menu\n";

        const int choice = readMenuChoice(0, 6);
        if (choice <= 0) {
            return;
        }

        switch (choice) {
            case 1:
                handleAssignManager(false);
                break;
            case 2:
                handleAssignManager(true);
                break;
            case 3:
                std::cout << "\n[Organisation Hierarchy]\n";
                service_.displayHierarchy(std::cout);
                break;
            case 4:
                handleDisplayDirectReports();
                break;
            case 5:
                handleDisplayAllDescendants();
                break;
            case 6:
                handleDisplayManagerChain();
                break;
            default:
                break;
        }
    }
}

void CLIHandler::handleAssignManager(bool allowClear) {
    if (service_.getTotalEmployeeCount() == 0) {
        std::cout << "Directory is empty.\n";
        return;
    }

    auto empId = readValidEmployeeId("Enter Employee ID (e.g., E001): ");
    if (!empId.has_value()) return;

    if (service_.searchById(*empId) == nullptr) {
        std::cout << "Error: Employee '" << *empId << "' not found.\n";
        return;
    }

    std::optional<std::string> managerId = std::nullopt;
    const std::string prompt = allowClear
        ? "Enter New Manager ID (leave blank or 'None' for top-level): "
        : "Enter Manager ID (e.g., E001): ";

    if (!readOptionalManagerId(prompt, *empId, allowClear, managerId)) {
        return;
    }

    if (service_.assignManager(*empId, managerId)) {
        std::cout << "Manager updated successfully for '" << *empId << "'.\n";
    } else {
        std::cout << "Error: " << service_.getLastError() << '\n';
    }
}

void CLIHandler::handleDisplayDirectReports() const {
    if (service_.getTotalEmployeeCount() == 0) {
        std::cout << "Directory is empty.\n";
        return;
    }

    auto mgrId = readValidEmployeeId("Enter Manager ID (e.g., E001): ");
    if (!mgrId.has_value()) return;

    service_.displayDirectReports(*mgrId, std::cout);
}

void CLIHandler::handleDisplayAllDescendants() const {
    if (service_.getTotalEmployeeCount() == 0) {
        std::cout << "Directory is empty.\n";
        return;
    }

    auto mgrId = readValidEmployeeId("Enter Manager ID (e.g., E001): ");
    if (!mgrId.has_value()) return;

    service_.getOrgTree().displayAllDescendants(*mgrId, std::cout);
}

void CLIHandler::handleDisplayManagerChain() const {
    if (service_.getTotalEmployeeCount() == 0) {
        std::cout << "Directory is empty.\n";
        return;
    }

    auto empId = readValidEmployeeId("Enter Employee ID (e.g., E001): ");
    if (!empId.has_value()) return;

    service_.displayManagerChain(*empId, std::cout);
}

// ============================================================================
// 5. Department Management
// ============================================================================

void CLIHandler::handleDepartmentManagementMenu() const {
    while (true) {
        std::cout << "\n--- Department Management ---\n"
                  << "1. Display Department-Wise Employee Lists\n"
                  << "2. Display Employee Count in a Department\n"
                  << "3. Search Employees in a Department\n"
                  << "0. Back to Main Menu\n";

        const int choice = readMenuChoice(0, 3);
        if (choice <= 0) {
            return;
        }

        switch (choice) {
            case 1:
                std::cout << "\n[All Departments]\n";
                service_.displayAllDepartments(std::cout);
                break;
            case 2:
                handleDepartmentEmployeeCount();
                break;
            case 3:
                handleSearchByDepartment();
                break;
            default:
                break;
        }
    }
}

void CLIHandler::handleDepartmentEmployeeCount() const {
    if (service_.getTotalEmployeeCount() == 0) {
        std::cout << "Directory is empty.\n";
        return;
    }

    auto dept = readValidDepartment("Enter Department Name (in double quotes, e.g., \"Engineering\"): ");
    if (!dept.has_value()) return;

    const std::size_t count = service_.getDepartmentEmployeeCount(*dept);
    std::cout << "Department '" << *dept << "' employee count: " << count << '\n';
}

// ============================================================================
// 6. Salary and Department Analytics
// ============================================================================

void CLIHandler::handleAnalyticsMenu() const {
    while (true) {
        std::cout << "\n--- Salary and Department Analytics ---\n"
                  << "1. Display Highest-Paid Employee\n"
                  << "2. Display Highest-Paid Employee in Each Department\n"
                  << "3. Display Average Department Salary\n"
                  << "4. Display Total Department Salary Expenditure\n"
                  << "0. Back to Main Menu\n";

        const int choice = readMenuChoice(0, 4);
        if (choice <= 0) {
            return;
        }

        switch (choice) {
            case 1:
                handleHighestPaidEmployee();
                break;
            case 2:
                std::cout << "\n[Highest-Paid Employee Per Department]\n";
                service_.displayHighestPaidPerDepartment(std::cout);
                break;
            case 3:
                handleDepartmentAverageSalary();
                break;
            case 4:
                handleDepartmentTotalSalary();
                break;
            default:
                break;
        }
    }
}

void CLIHandler::handleHighestPaidEmployee() const {
    auto highest = service_.getHighestPaidEmployee();
    if (!highest.has_value()) {
        std::cout << "Directory is empty. No employee records available.\n";
        return;
    }

    std::cout << "\n[Highest-Paid Employee]\n";
    printEmployee(*highest, std::cout);
}

void CLIHandler::handleDepartmentAverageSalary() const {
    if (service_.getTotalEmployeeCount() == 0) {
        std::cout << "Directory is empty.\n";
        return;
    }

    auto dept = readValidDepartment("Enter Department Name (in double quotes, e.g., \"Engineering\"): ");
    if (!dept.has_value()) return;

    const std::size_t count = service_.getDepartmentEmployeeCount(*dept);
    if (count == 0) {
        std::cout << "No employees found in department '" << *dept << "'.\n";
        return;
    }

    std::cout << std::fixed << std::setprecision(2)
              << "Average salary in '" << *dept << "': "
              << service_.getDepartmentAverageSalary(*dept) << '\n';
}

void CLIHandler::handleDepartmentTotalSalary() const {
    if (service_.getTotalEmployeeCount() == 0) {
        std::cout << "Directory is empty.\n";
        return;
    }

    auto dept = readValidDepartment("Enter Department Name (in double quotes, e.g., \"Engineering\"): ");
    if (!dept.has_value()) return;

    const std::size_t count = service_.getDepartmentEmployeeCount(*dept);
    if (count == 0) {
        std::cout << "No employees found in department '" << *dept << "'.\n";
        return;
    }

    std::cout << std::fixed << std::setprecision(2)
              << "Total salary expenditure in '" << *dept << "': "
              << service_.getDepartmentTotalSalary(*dept) << '\n';
}

// ============================================================================
// Strict Input Helpers
// ============================================================================

std::optional<std::string> CLIHandler::readLine(const std::string& prompt) const {
    std::cout << prompt;
    if (std::cin.fail() && !std::cin.eof()) {
        std::cin.clear();
    }

    std::string line;
    if (!std::getline(std::cin, line)) {
        return std::nullopt;
    }
    return trimWhitespace(line);
}

std::optional<std::string> CLIHandler::readValidatedField(
    const std::string& prompt,
    bool (*validator)(const std::string&, std::string*)) const {
    while (true) {
        auto line = readLine(prompt);
        if (!line.has_value()) {
            return std::nullopt;
        }

        std::string err;
        if (validator(*line, &err)) {
            return line;
        }
        std::cout << "Error: " << err << '\n';
    }
}

std::optional<std::string> CLIHandler::readQuotedField(
    const std::string& prompt,
    bool (*parser)(const std::string&, std::string&, std::string*)) const {
    while (true) {
        auto line = readLine(prompt);
        if (!line.has_value()) {
            return std::nullopt;
        }

        std::string extracted;
        std::string err;
        if (parser(*line, extracted, &err)) {
            return extracted;
        }
        std::cout << "Error: " << err << '\n';
    }
}

std::optional<std::string> CLIHandler::readValidEmployeeId(const std::string& prompt) const {
    return readValidatedField(prompt, validateEmployeeId);
}

std::optional<std::string> CLIHandler::readValidName(const std::string& prompt) const {
    return readQuotedField(prompt, parseQuotedName);
}

std::optional<std::string> CLIHandler::readValidDepartment(const std::string& prompt) const {
    return readQuotedField(prompt, parseQuotedDepartment);
}

std::optional<std::string> CLIHandler::readValidDesignation(const std::string& prompt) const {
    return readQuotedField(prompt, parseQuotedDesignation);
}

std::optional<double> CLIHandler::readValidSalary(const std::string& prompt) const {
    while (true) {
        auto line = readLine(prompt);
        if (!line.has_value()) {
            return std::nullopt;
        }

        double salary = 0.0;
        std::string err;
        if (parseSalary(*line, salary, &err)) {
            return salary;
        }
        std::cout << "Error: " << err << '\n';
    }
}

bool CLIHandler::readOptionalManagerId(
    const std::string& prompt,
    const std::string& employeeId,
    bool allowNone,
    std::optional<std::string>& outManagerId) const {
    while (true) {
        auto line = readLine(prompt);
        if (!line.has_value()) {
            return false;
        }

        if (line->empty() || (allowNone && equalsIgnoreCase(*line, "None"))) {
            if (allowNone) {
                outManagerId = std::nullopt;
                return true;
            }
            std::cout << "Error: Manager ID cannot be empty.\n";
            continue;
        }

        std::string err;
        if (!validateManagerId(employeeId, *line, &err)) {
            std::cout << "Error: " << err << '\n';
            continue;
        }

        if (service_.searchById(*line) == nullptr) {
            std::cout << "Error: Manager ID '" << *line << "' does not exist.\n";
            continue;
        }

        outManagerId = *line;
        return true;
    }
}

int CLIHandler::readMenuChoice(int minChoice, int maxChoice) const {
    while (true) {
        auto line = readLine("Select an option: ");
        if (!line.has_value()) {
            return -1;
        }

        int choice = 0;
        std::string err;
        if (parseMenuChoice(*line, minChoice, maxChoice, choice, &err)) {
            return choice;
        }
        std::cout << "Error: " << err << '\n';
    }
}
