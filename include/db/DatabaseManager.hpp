#ifndef DATABASE_MANAGER_HPP
#define DATABASE_MANAGER_HPP

#include "models/Employee.hpp"

#include <optional>
#include <string>
#include <vector>

struct sqlite3;

class DatabaseManager {
public:
    explicit DatabaseManager(const std::string& dbPath = "data/employees.db");
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    bool open();
    void close();
    bool isOpen() const;

    bool createEmployeesTable();

    bool beginTransaction();
    bool commitTransaction();
    bool rollbackTransaction();

    bool insertEmployee(const Employee& employee);
    bool updateEmployee(const Employee& employee);
    bool deleteEmployee(const std::string& employeeId);

    std::optional<Employee> getEmployeeById(const std::string& employeeId);
    std::vector<Employee> getAllEmployees();
    std::vector<Employee> searchEmployeesByName(const std::string& nameQuery);
    std::vector<Employee> searchEmployeesByDepartment(const std::string& department);

    const std::string& getLastError() const;

private:
    bool executePreparedStatement(const std::string& sql);
    Employee extractEmployeeFromRow(void* rawStmt) const;

    std::string dbPath_;
    sqlite3* db_ = nullptr;
    std::string lastError_;
};

#endif // DATABASE_MANAGER_HPP
