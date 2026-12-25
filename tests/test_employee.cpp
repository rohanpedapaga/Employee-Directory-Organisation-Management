#include "models/Employee.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <optional>
#include <sstream>
#include <string>

int main() {
    std::string err;

    // 1. Valid employee without manager (e.g. CEO)
    Employee ceo{
        "E001",
        "Rohan Kumar",
        "Management",
        "CEO",
        150000.0,
        std::nullopt
    };
    assert(validateEmployee(ceo, &err));
    assert(err.empty());

    // 2. Valid employee ID formats
    assert(validateEmployeeId("E1", &err));
    assert(validateEmployeeId("E001", &err));
    assert(validateEmployeeId("E12345", &err));

    // 3. Invalid employee ID formats
    assert(!validateEmployeeId("", &err));
    assert(!validateEmployeeId("   \t ", &err));
    assert(!validateEmployeeId("e001", &err));
    assert(!validateEmployeeId("E1.5", &err));
    assert(!validateEmployeeId("EABC", &err));
    assert(!validateEmployeeId("001", &err));
    assert(!validateEmployeeId("E 001", &err));
    assert(!validateEmployeeId("E001A", &err));
    assert(!validateEmployeeId("E", &err));
    assert(!validateEmployeeId("E001!", &err));

    // 4. Valid and invalid names (model-level)
    assert(validateName("Ram", &err));
    assert(validateName("Rohan", &err));
    assert(validateName("Rohan Kumar", &err));
    assert(validateName("Ananya Sharma", &err));
    assert(!validateName("Ab", &err));
    assert(!validateName("", &err));
    assert(!validateName("   ", &err));
    assert(!validateName("12345", &err));
    assert(!validateName("Rohan123", &err));
    assert(!validateName("@Rohan", &err));
    assert(!validateName(" Rohan", &err));
    assert(!validateName("Rohan ", &err));
    assert(!validateName("Rohan  Kumar", &err));

    // 4b. Quoted name parsing & validation
    std::string extracted;
    assert(parseQuotedName("\"Ram\"", extracted, &err) && extracted == "Ram");
    assert(parseQuotedName("\"Rohan Kumar\"", extracted, &err) && extracted == "Rohan Kumar");
    assert(parseQuotedName("\"Ananya Sharma\"", extracted, &err) && extracted == "Ananya Sharma");
    assert(!parseQuotedName("Rohan", extracted, &err));        // Unquoted
    assert(!parseQuotedName("'Rohan'", extracted, &err));      // Single-quoted
    assert(!parseQuotedName("Rohan\"", extracted, &err));      // Missing opening quote
    assert(!parseQuotedName("\"Rohan", extracted, &err));      // Missing closing quote
    assert(!parseQuotedName("\"\"", extracted, &err));         // Empty quoted
    assert(!parseQuotedName("\"   \"", extracted, &err));      // Whitespace-only quoted
    assert(!parseQuotedName("\"Ab\"", extracted, &err));       // Below min 3 letters
    assert(!parseQuotedName("\"123\"", extracted, &err));      // Numbers
    assert(!parseQuotedName("\"Rohan123\"", extracted, &err)); // Digits
    assert(!parseQuotedName("\"@Rohan\"", extracted, &err));   // Special chars
    assert(!parseQuotedName("\" Rohan\"", extracted, &err));   // Leading inner space
    assert(!parseQuotedName("\"Rohan \"", extracted, &err));   // Trailing inner space

    // 5. Valid and invalid departments (model + quoted)
    assert(validateDepartment("HR", &err));
    assert(validateDepartment("IT", &err));
    assert(validateDepartment("Engineering", &err));
    assert(validateDepartment("Human Resources", &err));
    assert(!validateDepartment("A", &err));
    assert(!validateDepartment("", &err));
    assert(!validateDepartment("   ", &err));
    assert(!validateDepartment("12345", &err));
    assert(!validateDepartment("Eng123", &err));
    assert(!validateDepartment("@@@", &err));

    assert(parseQuotedDepartment("\"HR\"", extracted, &err) && extracted == "HR");
    assert(parseQuotedDepartment("\"Human Resources\"", extracted, &err) && extracted == "Human Resources");
    assert(!parseQuotedDepartment("Engineering", extracted, &err));
    assert(!parseQuotedDepartment("\"A\"", extracted, &err));
    assert(!parseQuotedDepartment("\"HR123\"", extracted, &err));
    assert(!parseQuotedDepartment("\"@Finance\"", extracted, &err));
    assert(!parseQuotedDepartment("\" Finance\"", extracted, &err));

    // 6. Valid and invalid designations (model + quoted)
    assert(validateDesignation("CEO", &err));
    assert(validateDesignation("HR", &err));
    assert(validateDesignation("Technical Manager", &err));
    assert(validateDesignation("Co-Founder", &err));
    assert(!validateDesignation("A", &err));
    assert(!validateDesignation("", &err));
    assert(!validateDesignation("   ", &err));
    assert(!validateDesignation("12345", &err));
    assert(!validateDesignation("Dev@123", &err));
    assert(!validateDesignation("-Manager", &err));

    assert(parseQuotedDesignation("\"CEO\"", extracted, &err) && extracted == "CEO");
    assert(parseQuotedDesignation("\"Technical Manager\"", extracted, &err) && extracted == "Technical Manager");
    assert(!parseQuotedDesignation("Manager", extracted, &err));
    assert(!parseQuotedDesignation("\"A\"", extracted, &err));
    assert(!parseQuotedDesignation("\"Developer123\"", extracted, &err));
    assert(!parseQuotedDesignation("\"@Manager\"", extracted, &err));

    // 7. Salary parsing & validation
    double parsedSalary = -1.0;
    assert(parseSalary("50000", parsedSalary, &err) && parsedSalary == 50000.0);
    assert(parseSalary("75000.50", parsedSalary, &err) && std::fabs(parsedSalary - 75000.50) < 1e-6);
    assert(parseSalary("0", parsedSalary, &err) && parsedSalary == 0.0);

    assert(!parseSalary("-5000", parsedSalary, &err));
    assert(!parseSalary("abc", parsedSalary, &err));
    assert(!parseSalary("5000abc", parsedSalary, &err));
    assert(!parseSalary("50.5.5", parsedSalary, &err));
    assert(!parseSalary("NaN", parsedSalary, &err));
    assert(!parseSalary("Infinity", parsedSalary, &err));
    assert(!parseSalary("", parsedSalary, &err));
    assert(!parseSalary("   ", parsedSalary, &err));
    assert(!parseSalary("1e400", parsedSalary, &err));

    assert(!validateSalary(-0.01, &err));
    assert(!validateSalary(std::numeric_limits<double>::quiet_NaN(), &err));
    assert(!validateSalary(std::numeric_limits<double>::infinity(), &err));

    // 8. Menu choice parsing
    int menuChoice = -1;
    assert(parseMenuChoice("1", 1, 7, menuChoice, &err) && menuChoice == 1);
    assert(parseMenuChoice(" 7 ", 1, 7, menuChoice, &err) && menuChoice == 7);
    assert(!parseMenuChoice("", 1, 7, menuChoice, &err));
    assert(!parseMenuChoice("   ", 1, 7, menuChoice, &err));
    assert(!parseMenuChoice("1.5", 1, 7, menuChoice, &err));
    assert(!parseMenuChoice("abc", 1, 7, menuChoice, &err));
    assert(!parseMenuChoice("2abc", 1, 7, menuChoice, &err));
    assert(!parseMenuChoice("0", 1, 7, menuChoice, &err));
    assert(!parseMenuChoice("8", 1, 7, menuChoice, &err));
    assert(!parseMenuChoice("-1", 1, 7, menuChoice, &err));

    // 9. Manager ID validation
    assert(validateManagerId("E002", std::nullopt, &err));
    assert(validateManagerId("E002", std::optional<std::string>("E001"), &err));
    assert(!validateManagerId("E001", std::optional<std::string>("E001"), &err));
    assert(!validateManagerId("E002", std::optional<std::string>("e001"), &err));
    assert(!validateManagerId("E002", std::optional<std::string>("INVALID"), &err));
    assert(!validateManagerId("E002", std::optional<std::string>(""), &err));

    // 10. Formatted display check
    std::ostringstream oss;
    printEmployee(ceo, oss);
    const std::string ceoOut = oss.str();
    assert(ceoOut.find("E001") != std::string::npos);
    assert(ceoOut.find("Rohan Kumar") != std::string::npos);
    assert(ceoOut.find("150000.00") != std::string::npos);
    assert(ceoOut.find("None") != std::string::npos);

    std::cout << "All strict Employee & CLI validation tests passed successfully!" << std::endl;
    return 0;
}
