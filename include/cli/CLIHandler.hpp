#ifndef CLI_HANDLER_HPP
#define CLI_HANDLER_HPP

#include "service/DirectoryService.hpp"

#include <optional>
#include <string>

class CLIHandler {
public:
    explicit CLIHandler(DirectoryService& service);

    void run();

private:
    void printMainMenu() const;

    void handleEmployeeManagementMenu();
    void handleAddEmployee();
    void handleUpdateEmployee();
    void handleDeleteEmployee();
    void handleDisplayEmployeeDetails() const;

    void handleEmployeeSearchMenu() const;
    void handleSearchById() const;
    void handleSearchByName() const;
    void handleSearchByDepartment() const;

    void handleSortedDirectoryMenu() const;

    void handleOrganisationHierarchyMenu();
    void handleAssignManager(bool allowClear);
    void handleDisplayDirectReports() const;
    void handleDisplayAllDescendants() const;
    void handleDisplayManagerChain() const;

    void handleDepartmentManagementMenu() const;
    void handleDepartmentEmployeeCount() const;

    void handleAnalyticsMenu() const;
    void handleHighestPaidEmployee() const;
    void handleDepartmentAverageSalary() const;
    void handleDepartmentTotalSalary() const;

    std::optional<std::string> readLine(const std::string& prompt) const;
    std::optional<std::string> readValidatedField(
        const std::string& prompt,
        bool (*validator)(const std::string&, std::string*)) const;
    std::optional<std::string> readQuotedField(
        const std::string& prompt,
        bool (*parser)(const std::string&, std::string&, std::string*)) const;
    std::optional<std::string> readValidEmployeeId(const std::string& prompt) const;
    std::optional<std::string> readValidName(const std::string& prompt) const;
    std::optional<std::string> readValidDepartment(const std::string& prompt) const;
    std::optional<std::string> readValidDesignation(const std::string& prompt) const;
    std::optional<double> readValidSalary(const std::string& prompt) const;
    bool readOptionalManagerId(
        const std::string& prompt,
        const std::string& employeeId,
        bool allowNone,
        std::optional<std::string>& outManagerId) const;
    int readMenuChoice(int minChoice, int maxChoice) const;

    DirectoryService& service_;
};

#endif // CLI_HANDLER_HPP
