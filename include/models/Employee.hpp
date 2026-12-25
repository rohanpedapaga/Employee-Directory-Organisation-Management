#ifndef EMPLOYEE_HPP
#define EMPLOYEE_HPP

#include <iosfwd>
#include <optional>
#include <string>

struct Employee {
    std::string employeeId;
    std::string name;
    std::string department;
    std::string designation;
    double salary = 0.0;
    std::optional<std::string> managerId;
};

std::string trimWhitespace(const std::string& value);

bool validateEmployeeId(const std::string& employeeId, std::string* errorMessage = nullptr);
bool validateName(const std::string& name, std::string* errorMessage = nullptr);
bool validateDepartment(const std::string& department, std::string* errorMessage = nullptr);
bool validateDesignation(const std::string& designation, std::string* errorMessage = nullptr);
bool parseQuotedName(const std::string& rawInput, std::string& outName, std::string* errorMessage = nullptr);
bool parseQuotedDepartment(
    const std::string& rawInput,
    std::string& outDepartment,
    std::string* errorMessage = nullptr);
bool parseQuotedDesignation(
    const std::string& rawInput,
    std::string& outDesignation,
    std::string* errorMessage = nullptr);
bool validateSalary(double salary, std::string* errorMessage = nullptr);
bool parseSalary(const std::string& input, double& outSalary, std::string* errorMessage = nullptr);
bool parseMenuChoice(
    const std::string& input,
    int minChoice,
    int maxChoice,
    int& outChoice,
    std::string* errorMessage = nullptr);
bool validateManagerId(
    const std::string& employeeId,
    const std::optional<std::string>& managerId,
    std::string* errorMessage = nullptr);
bool validateEmployee(const Employee& employee, std::string* errorMessage = nullptr);

std::string formatEmployee(const Employee& employee);
void printEmployee(const Employee& employee, std::ostream& os);
void printEmployee(const Employee& employee);

#endif // EMPLOYEE_HPP
