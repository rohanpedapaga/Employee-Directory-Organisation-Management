#include "db/DatabaseManager.hpp"
#include "sqlite3.h"

#include <filesystem>

namespace {

class PreparedStatement {
public:
    PreparedStatement(sqlite3* db, const std::string& sql, std::string& errorOut)
        : db_(db), stmt_(nullptr) {
        if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt_, nullptr) != SQLITE_OK) {
            errorOut = sqlite3_errmsg(db_);
            stmt_ = nullptr;
        }
    }

    ~PreparedStatement() {
        if (stmt_ != nullptr) {
            sqlite3_finalize(stmt_);
        }
    }

    PreparedStatement(const PreparedStatement&) = delete;
    PreparedStatement& operator=(const PreparedStatement&) = delete;

    bool isValid() const { return stmt_ != nullptr; }
    sqlite3_stmt* get() const { return stmt_; }

private:
    sqlite3* db_;
    sqlite3_stmt* stmt_;
};

std::string readTextColumn(sqlite3_stmt* stmt, int col) {
    const unsigned char* text = sqlite3_column_text(stmt, col);
    return text != nullptr ? reinterpret_cast<const char*>(text) : "";
}

} // namespace

DatabaseManager::DatabaseManager(const std::string& dbPath)
    : dbPath_(dbPath) {}

DatabaseManager::~DatabaseManager() {
    close();
}

bool DatabaseManager::open() {
    if (db_ != nullptr) {
        return true;
    }

    std::error_code ec;
    std::filesystem::path pathObj(dbPath_);
    if (pathObj.has_parent_path()) {
        std::filesystem::create_directories(pathObj.parent_path(), ec);
        if (ec) {
            lastError_ = "Failed to create database directory: " + ec.message();
            return false;
        }
    }

    if (sqlite3_open(dbPath_.c_str(), &db_) != SQLITE_OK) {
        lastError_ = db_ != nullptr ? sqlite3_errmsg(db_) : "Unable to allocate SQLite handle";
        close();
        return false;
    }

    if (!executePreparedStatement("PRAGMA foreign_keys = ON;")) {
        close();
        return false;
    }

    lastError_.clear();
    return true;
}

void DatabaseManager::close() {
    if (db_ != nullptr) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
}

bool DatabaseManager::isOpen() const {
    return db_ != nullptr;
}

bool DatabaseManager::createEmployeesTable() {
    if (!isOpen()) {
        lastError_ = "Database is not open";
        return false;
    }

    const std::string sql = R"SQL(
        CREATE TABLE IF NOT EXISTS employees (
            employee_id TEXT PRIMARY KEY,
            name TEXT NOT NULL,
            department TEXT NOT NULL,
            designation TEXT NOT NULL,
            salary REAL NOT NULL,
            manager_id TEXT NULL,
            FOREIGN KEY (manager_id) REFERENCES employees(employee_id) ON DELETE SET NULL
        );
    )SQL";

    return executePreparedStatement(sql);
}

bool DatabaseManager::beginTransaction() {
    if (!isOpen()) {
        lastError_ = "Database is not open";
        return false;
    }
    return executePreparedStatement("BEGIN TRANSACTION;");
}

bool DatabaseManager::commitTransaction() {
    if (!isOpen()) {
        lastError_ = "Database is not open";
        return false;
    }
    return executePreparedStatement("COMMIT;");
}

bool DatabaseManager::rollbackTransaction() {
    if (!isOpen()) {
        lastError_ = "Database is not open";
        return false;
    }
    return executePreparedStatement("ROLLBACK;");
}

bool DatabaseManager::insertEmployee(const Employee& employee) {
    if (!isOpen()) {
        lastError_ = "Database is not open";
        return false;
    }

    const std::string sql = R"SQL(
        INSERT INTO employees (employee_id, name, department, designation, salary, manager_id)
        VALUES (?, ?, ?, ?, ?, ?);
    )SQL";

    PreparedStatement stmt(db_, sql, lastError_);
    if (!stmt.isValid()) {
        return false;
    }

    sqlite3_bind_text(stmt.get(), 1, employee.employeeId.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt.get(), 2, employee.name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt.get(), 3, employee.department.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt.get(), 4, employee.designation.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt.get(), 5, employee.salary);

    if (employee.managerId.has_value() && !employee.managerId->empty()) {
        sqlite3_bind_text(stmt.get(), 6, employee.managerId->c_str(), -1, SQLITE_TRANSIENT);
    } else {
        sqlite3_bind_null(stmt.get(), 6);
    }

    if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
        lastError_ = sqlite3_errmsg(db_);
        return false;
    }

    lastError_.clear();
    return true;
}

bool DatabaseManager::updateEmployee(const Employee& employee) {
    if (!isOpen()) {
        lastError_ = "Database is not open";
        return false;
    }

    const std::string sql = R"SQL(
        UPDATE employees
        SET name = ?, department = ?, designation = ?, salary = ?, manager_id = ?
        WHERE employee_id = ?;
    )SQL";

    PreparedStatement stmt(db_, sql, lastError_);
    if (!stmt.isValid()) {
        return false;
    }

    sqlite3_bind_text(stmt.get(), 1, employee.name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt.get(), 2, employee.department.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt.get(), 3, employee.designation.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt.get(), 4, employee.salary);

    if (employee.managerId.has_value() && !employee.managerId->empty()) {
        sqlite3_bind_text(stmt.get(), 5, employee.managerId->c_str(), -1, SQLITE_TRANSIENT);
    } else {
        sqlite3_bind_null(stmt.get(), 5);
    }

    sqlite3_bind_text(stmt.get(), 6, employee.employeeId.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
        lastError_ = sqlite3_errmsg(db_);
        return false;
    }

    if (sqlite3_changes(db_) == 0) {
        lastError_ = "Employee not found: " + employee.employeeId;
        return false;
    }

    lastError_.clear();
    return true;
}

bool DatabaseManager::deleteEmployee(const std::string& employeeId) {
    if (!isOpen()) {
        lastError_ = "Database is not open";
        return false;
    }

    const std::string sql = "DELETE FROM employees WHERE employee_id = ?;";

    PreparedStatement stmt(db_, sql, lastError_);
    if (!stmt.isValid()) {
        return false;
    }

    sqlite3_bind_text(stmt.get(), 1, employeeId.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
        lastError_ = sqlite3_errmsg(db_);
        return false;
    }

    if (sqlite3_changes(db_) == 0) {
        lastError_ = "Employee not found: " + employeeId;
        return false;
    }

    lastError_.clear();
    return true;
}

std::optional<Employee> DatabaseManager::getEmployeeById(const std::string& employeeId) {
    if (!isOpen()) {
        lastError_ = "Database is not open";
        return std::nullopt;
    }

    const std::string sql = R"SQL(
        SELECT employee_id, name, department, designation, salary, manager_id
        FROM employees
        WHERE employee_id = ?;
    )SQL";

    PreparedStatement stmt(db_, sql, lastError_);
    if (!stmt.isValid()) {
        return std::nullopt;
    }

    sqlite3_bind_text(stmt.get(), 1, employeeId.c_str(), -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt.get());
    if (rc == SQLITE_ROW) {
        lastError_.clear();
        return extractEmployeeFromRow(stmt.get());
    }

    if (rc != SQLITE_DONE) {
        lastError_ = sqlite3_errmsg(db_);
    } else {
        lastError_.clear();
    }

    return std::nullopt;
}

std::vector<Employee> DatabaseManager::getAllEmployees() {
    std::vector<Employee> results;
    if (!isOpen()) {
        lastError_ = "Database is not open";
        return results;
    }

    const std::string sql = R"SQL(
        SELECT employee_id, name, department, designation, salary, manager_id
        FROM employees;
    )SQL";

    PreparedStatement stmt(db_, sql, lastError_);
    if (!stmt.isValid()) {
        return results;
    }

    int rc = SQLITE_OK;
    while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
        results.push_back(extractEmployeeFromRow(stmt.get()));
    }

    if (rc != SQLITE_DONE) {
        lastError_ = sqlite3_errmsg(db_);
        results.clear();
    } else {
        lastError_.clear();
    }

    return results;
}

std::vector<Employee> DatabaseManager::searchEmployeesByName(const std::string& nameQuery) {
    std::vector<Employee> results;
    if (!isOpen()) {
        lastError_ = "Database is not open";
        return results;
    }

    const std::string sql = R"SQL(
        SELECT employee_id, name, department, designation, salary, manager_id
        FROM employees
        WHERE name LIKE ? COLLATE NOCASE;
    )SQL";

    PreparedStatement stmt(db_, sql, lastError_);
    if (!stmt.isValid()) {
        return results;
    }

    const std::string pattern = "%" + nameQuery + "%";
    sqlite3_bind_text(stmt.get(), 1, pattern.c_str(), -1, SQLITE_TRANSIENT);

    int rc = SQLITE_OK;
    while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
        results.push_back(extractEmployeeFromRow(stmt.get()));
    }

    if (rc != SQLITE_DONE) {
        lastError_ = sqlite3_errmsg(db_);
        results.clear();
    } else {
        lastError_.clear();
    }

    return results;
}

std::vector<Employee> DatabaseManager::searchEmployeesByDepartment(const std::string& department) {
    std::vector<Employee> results;
    if (!isOpen()) {
        lastError_ = "Database is not open";
        return results;
    }

    const std::string sql = R"SQL(
        SELECT employee_id, name, department, designation, salary, manager_id
        FROM employees
        WHERE department = ? COLLATE NOCASE;
    )SQL";

    PreparedStatement stmt(db_, sql, lastError_);
    if (!stmt.isValid()) {
        return results;
    }

    sqlite3_bind_text(stmt.get(), 1, department.c_str(), -1, SQLITE_TRANSIENT);

    int rc = SQLITE_OK;
    while ((rc = sqlite3_step(stmt.get())) == SQLITE_ROW) {
        results.push_back(extractEmployeeFromRow(stmt.get()));
    }

    if (rc != SQLITE_DONE) {
        lastError_ = sqlite3_errmsg(db_);
        results.clear();
    } else {
        lastError_.clear();
    }

    return results;
}

const std::string& DatabaseManager::getLastError() const {
    return lastError_;
}

bool DatabaseManager::executePreparedStatement(const std::string& sql) {
    PreparedStatement stmt(db_, sql, lastError_);
    if (!stmt.isValid()) {
        return false;
    }

    if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
        lastError_ = sqlite3_errmsg(db_);
        return false;
    }

    lastError_.clear();
    return true;
}

Employee DatabaseManager::extractEmployeeFromRow(void* rawStmt) const {
    auto* stmt = static_cast<sqlite3_stmt*>(rawStmt);
    Employee emp;
    emp.employeeId = readTextColumn(stmt, 0);
    emp.name = readTextColumn(stmt, 1);
    emp.department = readTextColumn(stmt, 2);
    emp.designation = readTextColumn(stmt, 3);
    emp.salary = sqlite3_column_double(stmt, 4);

    if (sqlite3_column_type(stmt, 5) != SQLITE_NULL) {
        emp.managerId = readTextColumn(stmt, 5);
    } else {
        emp.managerId = std::nullopt;
    }

    return emp;
}
