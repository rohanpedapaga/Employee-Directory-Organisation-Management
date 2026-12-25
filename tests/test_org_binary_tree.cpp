#include "ds/OrgBinaryTree.hpp"

#include <cassert>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

int main() {
    OrgBinaryTree tree;

    // 1. Empty tree checks
    assert(tree.empty());
    assert(tree.size() == 0);
    assert(tree.searchById("E001") == nullptr);
    assert(!tree.removeEmployee("E001"));

    std::ostringstream emptyOut;
    tree.displayHierarchy(emptyOut);
    assert(emptyOut.str().find("[Empty organisation hierarchy]") != std::string::npos);

    // 2. Root employee insertion (using Employee model & direct overload)
    Employee ceo{"E001", "Alice", "Executive", "CEO", 250000.0, std::nullopt};
    assert(tree.insertEmployee(ceo));
    assert(!tree.empty());
    assert(tree.size() == 1);

    // 3. Duplicate employee rejection
    assert(!tree.insertEmployee("E001", "Alice Duplicate"));
    assert(tree.size() == 1);

    // 4. Invalid manager rejection & self-management rejection
    assert(!tree.insertEmployee("E099", "Orphan", "NON_EXISTENT"));
    assert(!tree.insertEmployee("E098", "SelfMgr", "E098"));

    // 5. Multiple employees under one manager
    assert(tree.insertEmployee("E002", "Bob", "E001"));
    assert(tree.insertEmployee("E003", "Charlie", "E001"));
    assert(tree.insertEmployee("E004", "Diana", "E002"));
    assert(tree.insertEmployee("E005", "Evan", "E002"));
    assert(tree.insertEmployee("E006", "Fiona", "E004"));
    assert(tree.size() == 6);

    // 6. Successful and unsuccessful searching
    OrgNode* fiona = tree.searchById("E006");
    assert(fiona != nullptr && fiona->name == "Fiona");
    assert(fiona->parent != nullptr && fiona->parent->employeeId == "E004");
    assert(tree.searchById("E999") == nullptr);

    // 7. Direct report display (including manager with no direct reports)
    std::ostringstream directOut;
    tree.displayDirectReports("E002", directOut);
    assert(directOut.str().find("E004 (Diana)") != std::string::npos);
    assert(directOut.str().find("E005 (Evan)") != std::string::npos);
    assert(directOut.str().find("E006") == std::string::npos);

    std::ostringstream noReportsOut;
    tree.displayDirectReports("E006", noReportsOut);
    assert(noReportsOut.str().find("[No direct reports]") != std::string::npos);

    // 8. Complete hierarchy traversal & all descendants display
    std::ostringstream hierOut;
    tree.displayHierarchy(hierOut);
    assert(hierOut.str().find("E001 Alice") != std::string::npos);
    assert(hierOut.str().find("└── E006 Fiona") != std::string::npos);

    std::ostringstream descOut;
    tree.displayAllDescendants("E002", descOut);
    assert(descOut.str().find("├── E004 Diana") != std::string::npos);
    assert(descOut.str().find("└── E005 Evan") != std::string::npos);
    assert(descOut.str().find("└── E006 Fiona") != std::string::npos);
    assert(descOut.str().find("E003") == std::string::npos);

    // 9. Manager chain display
    std::ostringstream chainOut;
    tree.displayManagerChain("E006", chainOut);
    assert(chainOut.str().find("E006 (Fiona) -> E004 (Diana) -> E002 (Bob) -> E001 (Alice)") != std::string::npos);

    // 10. Circular relationship rejection
    // E001 is an ancestor of E006 -> E001 cannot report to E006
    assert(!tree.assignManager("E001", "E006"));
    // E002 is an ancestor of E004 -> E002 cannot report to E004
    assert(!tree.assignManager("E002", "E004"));
    // Self-assignment rejected
    assert(!tree.assignManager("E002", "E002"));

    // 11. Manager reassignment (move E005 from E002 to E003)
    assert(tree.assignManager("E005", "E003"));
    assert(tree.searchById("E005")->parent->employeeId == "E003");
    assert(tree.changeManager("E005", "E002"));
    assert(tree.searchById("E005")->parent->employeeId == "E002");

    // 12. Safe employee deletion
    // Deleting E002 without reassignment must fail because E002 has direct reports (E004, E005)
    assert(!tree.removeEmployee("E002"));
    // Deleting with invalid reassignment target must fail
    assert(!tree.removeEmployee("E002", "INVALID_ID"));
    assert(!tree.removeEmployee("E002", "E002"));
    assert(tree.searchById("E002") != nullptr);

    // Deleting E002 with valid reassignment to E003 moves E004 and E005 under E003
    assert(tree.removeEmployee("E002", "E003"));
    assert(tree.searchById("E002") == nullptr);
    assert(tree.searchById("E004")->parent->employeeId == "E003");
    assert(tree.searchById("E005")->parent->employeeId == "E003");
    assert(tree.searchById("E006")->parent->employeeId == "E004");
    assert(tree.size() == 5);

    // Deleting leaf employee E006 requires no reassignment
    assert(tree.removeEmployee("E006"));
    assert(tree.searchById("E006") == nullptr);
    assert(tree.size() == 4);

    // Deleting root E001 by promoting direct report E003
    assert(tree.removeEmployee("E001", "E003"));
    assert(tree.searchById("E001") == nullptr);
    assert(tree.searchById("E003")->parent == nullptr);
    assert(tree.searchById("E004")->parent->employeeId == "E003");
    assert(tree.size() == 3);

    std::cout << "Final hierarchy after tests:\n";
    tree.displayHierarchy(std::cout);
    std::cout << "\nAll OrgBinaryTree tests passed successfully!" << std::endl;

    return 0;
}
