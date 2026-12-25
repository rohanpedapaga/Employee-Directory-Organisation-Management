#include "ds/AVLTree.hpp"

#include <cassert>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

namespace {

Employee makeEmp(
    const std::string& id,
    const std::string& name,
    double salary = 100000.0) {
    return Employee{id, name, "Engineering", "Engineer", salary, std::nullopt};
}

} // namespace

int main() {
    // 1. Empty tree operations
    AVLTree emptyTree(AVLKeyMode::BY_ID);
    assert(emptyTree.empty());
    assert(emptyTree.size() == 0);
    assert(emptyTree.height() == 0);
    assert(emptyTree.isBalanced());
    assert(emptyTree.searchById("E001") == nullptr);
    assert(!emptyTree.removeById("E001"));

    std::ostringstream emptyOut;
    emptyTree.inorder(emptyOut);
    assert(emptyOut.str().find("[Empty AVL Tree]") != std::string::npos);

    // 2. Test LL Rotation (Right Rotation): insert E030 -> E020 -> E010
    {
        AVLTree llTree(AVLKeyMode::BY_ID);
        assert(llTree.insert(makeEmp("E030", "Zack")));
        assert(llTree.insert(makeEmp("E020", "Maya")));
        assert(llTree.insert(makeEmp("E010", "Adam")));
        assert(llTree.isBalanced());
        assert(llTree.height() == 2);
        assert(llTree.root()->data.employeeId == "E020");
        assert(llTree.root()->left->data.employeeId == "E010");
        assert(llTree.root()->right->data.employeeId == "E030");
    }

    // 3. Test RR Rotation (Left Rotation): insert E010 -> E020 -> E030
    {
        AVLTree rrTree(AVLKeyMode::BY_ID);
        assert(rrTree.insert(makeEmp("E010", "Adam")));
        assert(rrTree.insert(makeEmp("E020", "Maya")));
        assert(rrTree.insert(makeEmp("E030", "Zack")));
        assert(rrTree.isBalanced());
        assert(rrTree.height() == 2);
        assert(rrTree.root()->data.employeeId == "E020");
        assert(rrTree.root()->left->data.employeeId == "E010");
        assert(rrTree.root()->right->data.employeeId == "E030");
    }

    // 4. Test LR Rotation (Left-Right Rotation): insert E030 -> E010 -> E020
    {
        AVLTree lrTree(AVLKeyMode::BY_ID);
        assert(lrTree.insert(makeEmp("E030", "Zack")));
        assert(lrTree.insert(makeEmp("E010", "Adam")));
        assert(lrTree.insert(makeEmp("E020", "Maya")));
        assert(lrTree.isBalanced());
        assert(lrTree.height() == 2);
        assert(lrTree.root()->data.employeeId == "E020");
        assert(lrTree.root()->left->data.employeeId == "E010");
        assert(lrTree.root()->right->data.employeeId == "E030");
    }

    // 5. Test RL Rotation (Right-Left Rotation): insert E010 -> E030 -> E020
    {
        AVLTree rlTree(AVLKeyMode::BY_ID);
        assert(rlTree.insert(makeEmp("E010", "Adam")));
        assert(rlTree.insert(makeEmp("E030", "Zack")));
        assert(rlTree.insert(makeEmp("E020", "Maya")));
        assert(rlTree.isBalanced());
        assert(rlTree.height() == 2);
        assert(rlTree.root()->data.employeeId == "E020");
        assert(rlTree.root()->left->data.employeeId == "E010");
        assert(rlTree.root()->right->data.employeeId == "E030");
    }

    // 6. ID-based AVL Tree: insertion, duplicates, searching, sorted inorder, and deletions
    AVLTree idTree(AVLKeyMode::BY_ID);
    assert(idTree.insert(makeEmp("E004", "Diana")));
    assert(idTree.insert(makeEmp("E002", "Bob")));
    assert(idTree.insert(makeEmp("E006", "Fiona")));
    assert(idTree.insert(makeEmp("E001", "Alice")));
    assert(idTree.insert(makeEmp("E003", "Charlie")));
    assert(idTree.insert(makeEmp("E005", "Evan")));
    assert(idTree.insert(makeEmp("E007", "George")));
    assert(idTree.size() == 7);
    assert(idTree.isBalanced());

    // Duplicate ID rejection
    assert(!idTree.insert(makeEmp("E004", "Diana Clone")));
    assert(idTree.size() == 7);

    // Search
    assert(idTree.searchById("E005") != nullptr && idTree.searchById("E005")->name == "Evan");
    assert(idTree.searchById("E999") == nullptr);

    // Sorted inorder traversal check (E001..E007)
    std::ostringstream idInorder;
    idTree.inorder(idInorder);
    const std::string idStr = idInorder.str();
    assert(idStr.find("E001") < idStr.find("E002"));
    assert(idStr.find("E002") < idStr.find("E003"));
    assert(idStr.find("E003") < idStr.find("E004"));
    assert(idStr.find("E004") < idStr.find("E005"));
    assert(idStr.find("E005") < idStr.find("E006"));
    assert(idStr.find("E006") < idStr.find("E007"));

    // Preorder and postorder traversals
    std::ostringstream preOut, postOut;
    idTree.preorder(preOut);
    idTree.postorder(postOut);
    assert(!preOut.str().empty());
    assert(!postOut.str().empty());

    // Deletion cases:
    // Leaf node (E001)
    assert(idTree.removeById("E001"));
    assert(idTree.isBalanced());
    assert(idTree.searchById("E001") == nullptr);

    // Node with one child or two children, and root deletion
    assert(idTree.removeById("E002"));
    assert(idTree.isBalanced());
    assert(idTree.removeById("E004")); // Root in balanced 1..7 tree
    assert(idTree.isBalanced());
    assert(idTree.size() == 4);

    // Delete missing ID
    assert(!idTree.removeById("E999"));

    // 7. Name-based AVL Tree: identical names with employeeId tie-breaker
    AVLTree nameTree(AVLKeyMode::BY_NAME);
    assert(nameTree.insert(makeEmp("E003", "John")));
    assert(nameTree.insert(makeEmp("E001", "John")));
    assert(nameTree.insert(makeEmp("E002", "Alice")));
    assert(nameTree.insert(makeEmp("E004", "Zara")));
    assert(nameTree.size() == 4);
    assert(nameTree.isBalanced());

    // Exact same (name, employeeId) duplicate rejected
    assert(!nameTree.insert(makeEmp("E001", "John")));
    assert(nameTree.size() == 4);

    // Inorder must list Alice (E002), John (E001), John (E003), Zara (E004)
    std::ostringstream nameInorder;
    nameTree.inorder(nameInorder);
    const std::string nameStr = nameInorder.str();
    assert(nameStr.find("E002 | Alice") < nameStr.find("E001 | John"));
    assert(nameStr.find("E001 | John") < nameStr.find("E003 | John"));
    assert(nameStr.find("E003 | John") < nameStr.find("E004 | Zara"));

    // Search by name returns both Johns
    std::ostringstream johnOut;
    nameTree.searchByName("John", johnOut);
    assert(johnOut.str().find("E001 | John") != std::string::npos);
    assert(johnOut.str().find("E003 | John") != std::string::npos);

    // Remove one John by ID from nameTree
    assert(nameTree.removeById("E001"));
    assert(nameTree.isBalanced());
    assert(nameTree.searchById("E001") == nullptr);
    assert(nameTree.searchById("E003") != nullptr);
    assert(nameTree.size() == 3);

    std::cout << "ID-based AVL Inorder:\n";
    idTree.inorder(std::cout);
    std::cout << "\nName-based AVL Inorder:\n";
    nameTree.inorder(std::cout);
    std::cout << "\nAll AVLTree tests passed successfully!" << std::endl;

    return 0;
}
