#include "models/Employee.hpp"

#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {

bool isBlank(const std::string& value) {
    for (unsigned char ch : value) {
        if (!std::isspace(ch)) {
            return false;
        }
    }
    return true;
}

bool setError(std::string* errorMessage, const std::string& message) {
    if (errorMessage != nullptr) {
        *errorMessage = message;
    }
    return false;
}

bool isLetterOrUtf8(unsigned char ch) {
    return std::isalpha(ch) != 0 || ch >= 0x80;
}

bool hasLeadingOrTrailingWhitespace(const std::string& value) {
    if (value.empty()) {
        return false;
    }
    return std::isspace(static_cast<unsigned char>(value.front())) != 0 ||
           std::isspace(static_cast<unsigned char>(value.back())) != 0;
}

bool validateTextField(
    const std::string& value,
    const std::string& fieldLabel,
    std::size_t minLetters,
    bool allowHyphen,
    std::string* errorMessage) {
    if (isBlank(value)) {
        return setError(errorMessage, fieldLabel + " cannot be empty.");
    }
    if (hasLeadingOrTrailingWhitespace(value)) {
        return setError(errorMessage, fieldLabel + " cannot have leading or trailing spaces.");
    }

    std::size_t letterCount = 0;
    bool prevWasSpace = false;
    for (std::size_t i = 0; i < value.size(); ++i) {
        const unsigned char ch = static_cast<unsigned char>(value[i]);
        if (isLetterOrUtf8(ch)) {
            ++letterCount;
            prevWasSpace = false;
            continue;
        }
        if (ch == ' ') {
            if (prevWasSpace) {
                return setError(errorMessage, fieldLabel + " cannot contain consecutive spaces.");
            }
            prevWasSpace = true;
            continue;
        }
        if (allowHyphen && ch == '-') {
            if (i == 0 || i + 1 == value.size()) {
                return setError(errorMessage, fieldLabel + " cannot start or end with a hyphen.");
            }
            prevWasSpace = false;
            continue;
        }
        if (std::isdigit(ch)) {
            return setError(errorMessage, fieldLabel + " cannot contain numeric digits.");
        }
        return setError(errorMessage, fieldLabel + " contains invalid special characters.");
    }

    if (letterCount < minLetters) {
        return setError(
            errorMessage,
            fieldLabel + " must contain at least " + std::to_string(minLetters) +
                " alphabetic characters.");
    }
    return true;
}

bool extractQuotedContent(
    const std::string& rawInput,
    const std::string& fieldLabel,
    std::string& outExtracted,
    std::string* errorMessage) {
    const std::string trimmed = trimWhitespace(rawInput);
    if (trimmed.size() < 2 || trimmed.front() != '"' || trimmed.back() != '"') {
        return setError(
            errorMessage,
            fieldLabel + " must be enclosed in double quotation marks (e.g., \"Example\").");
    }

    outExtracted = trimmed.substr(1, trimmed.size() - 2);
    return true;
}

} // namespace

std::string trimWhitespace(const std::string& value) {
    std::size_t start = 0;
    while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start]))) {
        ++start;
    }
    std::size_t end = value.size();
    while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
        --end;
    }
    return value.substr(start, end - start);
}

bool validateEmployeeId(const std::string& employeeId, std::string* errorMessage) {
    if (isBlank(employeeId)) {
        return setError(errorMessage, "Employee ID cannot be empty.");
    }
    if (employeeId.size() < 2 || employeeId[0] != 'E') {
        return setError(
            errorMessage,
            "Employee ID must start with uppercase 'E' followed by digits (e.g., E001).");
    }
    for (std::size_t i = 1; i < employeeId.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(employeeId[i]))) {
            return setError(
                errorMessage,
                "Employee ID must contain only digits after 'E' (e.g., E001).");
        }
    }
    return true;
}

bool validateName(const std::string& name, std::string* errorMessage) {
    return validateTextField(name, "Employee name", 3, false, errorMessage);
}

bool validateDepartment(const std::string& department, std::string* errorMessage) {
    return validateTextField(department, "Department", 2, false, errorMessage);
}

bool validateDesignation(const std::string& designation, std::string* errorMessage) {
    return validateTextField(designation, "Designation", 2, true, errorMessage);
}

bool parseQuotedName(
    const std::string& rawInput,
    std::string& outName,
    std::string* errorMessage) {
    std::string extracted;
    if (!extractQuotedContent(rawInput, "Employee name", extracted, errorMessage)) {
        return false;
    }
    if (!validateName(extracted, errorMessage)) {
        return false;
    }
    outName = extracted;
    if (errorMessage != nullptr) {
        errorMessage->clear();
    }
    return true;
}

bool parseQuotedDepartment(
    const std::string& rawInput,
    std::string& outDepartment,
    std::string* errorMessage) {
    std::string extracted;
    if (!extractQuotedContent(rawInput, "Department", extracted, errorMessage)) {
        return false;
    }
    if (!validateDepartment(extracted, errorMessage)) {
        return false;
    }
    outDepartment = extracted;
    if (errorMessage != nullptr) {
        errorMessage->clear();
    }
    return true;
}

bool parseQuotedDesignation(
    const std::string& rawInput,
    std::string& outDesignation,
    std::string* errorMessage) {
    std::string extracted;
    if (!extractQuotedContent(rawInput, "Designation", extracted, errorMessage)) {
        return false;
    }
    if (!validateDesignation(extracted, errorMessage)) {
        return false;
    }
    outDesignation = extracted;
    if (errorMessage != nullptr) {
        errorMessage->clear();
    }
    return true;
}

bool validateSalary(double salary, std::string* errorMessage) {
    if (!std::isfinite(salary)) {
        return setError(errorMessage, "Salary must be a valid finite number.");
    }
    if (salary < 0.0) {
        return setError(errorMessage, "Salary must be greater than or equal to zero.");
    }
    return true;
}

bool parseSalary(const std::string& input, double& outSalary, std::string* errorMessage) {
    const std::string trimmed = trimWhitespace(input);
    if (trimmed.empty()) {
        return setError(errorMessage, "Salary cannot be empty.");
    }

    if (trimmed[0] == '-') {
        return setError(errorMessage, "Salary must be greater than or equal to zero.");
    }

    bool seenDot = false;
    bool seenDigit = false;
    for (unsigned char ch : trimmed) {
        if (std::isdigit(ch)) {
            seenDigit = true;
        } else if (ch == '.') {
            if (seenDot) {
                return setError(errorMessage, "Invalid salary format: multiple decimal points.");
            }
            seenDot = true;
        } else {
            return setError(errorMessage, "Invalid salary value. Enter a non-negative number.");
        }
    }

    if (!seenDigit) {
        return setError(errorMessage, "Invalid salary value. Enter a non-negative number.");
    }

    errno = 0;
    char* endPtr = nullptr;
    const double parsed = std::strtod(trimmed.c_str(), &endPtr);
    if (errno == ERANGE || endPtr != trimmed.c_str() + trimmed.size()) {
        return setError(errorMessage, "Salary value is out of representable range.");
    }

    if (!validateSalary(parsed, errorMessage)) {
        return false;
    }

    outSalary = parsed;
    if (errorMessage != nullptr) {
        errorMessage->clear();
    }
    return true;
}

bool parseMenuChoice(
    const std::string& input,
    int minChoice,
    int maxChoice,
    int& outChoice,
    std::string* errorMessage) {
    const std::string trimmed = trimWhitespace(input);
    if (trimmed.empty()) {
        return setError(errorMessage, "Menu choice cannot be empty.");
    }

    for (unsigned char ch : trimmed) {
        if (!std::isdigit(ch)) {
            return setError(
                errorMessage,
                "Invalid choice. Enter an integer between " +
                    std::to_string(minChoice) + " and " + std::to_string(maxChoice) + ".");
        }
    }

    try {
        const int parsed = std::stoi(trimmed);
        if (parsed < minChoice || parsed > maxChoice) {
            return setError(
                errorMessage,
                "Invalid choice. Enter an integer between " +
                    std::to_string(minChoice) + " and " + std::to_string(maxChoice) + ".");
        }
        outChoice = parsed;
        if (errorMessage != nullptr) {
            errorMessage->clear();
        }
        return true;
    } catch (const std::out_of_range&) {
        return setError(
            errorMessage,
            "Invalid choice. Enter an integer between " +
                std::to_string(minChoice) + " and " + std::to_string(maxChoice) + ".");
    }
}

bool validateManagerId(
    const std::string& employeeId,
    const std::optional<std::string>& managerId,
    std::string* errorMessage) {
    if (!managerId.has_value()) {
        return true;
    }
    if (isBlank(*managerId)) {
        return setError(errorMessage, "Manager ID cannot be empty when specified.");
    }
    if (!validateEmployeeId(*managerId, errorMessage)) {
        return false;
    }
    if (*managerId == employeeId) {
        return setError(errorMessage, "An employee cannot have their own ID as manager ID.");
    }
    return true;
}

bool validateEmployee(const Employee& employee, std::string* errorMessage) {
    if (!validateEmployeeId(employee.employeeId, errorMessage)) {
        return false;
    }
    if (!validateName(employee.name, errorMessage)) {
        return false;
    }
    if (!validateDepartment(employee.department, errorMessage)) {
        return false;
    }
    if (!validateDesignation(employee.designation, errorMessage)) {
        return false;
    }
    if (!validateSalary(employee.salary, errorMessage)) {
        return false;
    }
    if (!validateManagerId(employee.employeeId, employee.managerId, errorMessage)) {
        return false;
    }
    if (errorMessage != nullptr) {
        errorMessage->clear();
    }
    return true;
}

std::string formatEmployee(const Employee& employee) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << "Employee ID : " << employee.employeeId << '\n'
        << "Name        : " << employee.name << '\n'
        << "Department  : " << employee.department << '\n'
        << "Designation : " << employee.designation << '\n'
        << "Salary      : " << employee.salary << '\n'
        << "Manager ID  : " << (employee.managerId.has_value() ? *employee.managerId : "None");
    return oss.str();
}

void printEmployee(const Employee& employee, std::ostream& os) {
    os << formatEmployee(employee) << '\n';
}

void printEmployee(const Employee& employee) {
    printEmployee(employee, std::cout);
}
