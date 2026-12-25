#include "ds/HashTable.hpp"

#include <cassert>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

Employee makeEmployee(
    const std::string& id,
    const std::string& name,
    const std::string& dept = "Engineering",
    double salary = 100000.0) {
    return Employee{id, name, dept, "Engineer", salary, std::nullopt};
}

} // namespace

int main() {
    HashTable ht;

    // 1. Empty table operations
    assert(ht.empty());
    assert(ht.size() == 0);
    assert(ht.capacity() == HashTable::INITIAL_CAPACITY);
    assert(ht.search("E001") == nullptr);
    assert(!ht.update(makeEmployee("E001", "Nobody")));
    assert(!ht.remove("E001"));

    std::ostringstream emptyOut;
    ht.display(emptyOut);
    assert(emptyOut.str().find("[Empty]") != std::string::npos);

    // 2. Basic insertion and successful / unsuccessful searching
    assert(ht.insert(makeEmployee("E001", "Alice")));
    assert(ht.insert(makeEmployee("E002", "Bob")));
    assert(ht.size() == 2);
    assert(!ht.empty());

    Employee* found = ht.search("E001");
    assert(found != nullptr && found->name == "Alice");
    assert(ht.search("E999") == nullptr);

    // 3. Duplicate ID rejection
    assert(!ht.insert(makeEmployee("E001", "Alice Duplicate")));
    assert(ht.size() == 2);
    assert(ht.search("E001")->name == "Alice");

    // 4. Updating employee details
    Employee updatedBob = makeEmployee("E002", "Bob Updated", "Product", 135000.0);
    assert(ht.update(updatedBob));
    Employee* bobPtr = ht.search("E002");
    assert(bobPtr != nullptr && bobPtr->name == "Bob Updated" && bobPtr->department == "Product");
    assert(!ht.update(makeEmployee("E404", "Missing")));

    // 5. Collision handling & deleting first, middle, and last node in a bucket
    HashTable collisionTable;
    const std::size_t targetBucket = 3;
    std::vector<std::string> collidingIds;
    for (int i = 1; collidingIds.size() < 4 && i < 500; ++i) {
        std::string candidate = "COL_" + std::to_string(i);
        if (collisionTable.bucketIndex(candidate) == targetBucket) {
            collidingIds.push_back(candidate);
        }
    }
    assert(collidingIds.size() == 4);

    // Insert 4 keys into the exact same bucket (head-insertion order: [3] -> [2] -> [1] -> [0])
    for (const auto& id : collidingIds) {
        assert(collisionTable.insert(makeEmployee(id, "User_" + id)));
    }
    assert(collisionTable.size() == 4);
    assert(collisionTable.capacity() == 10); // No rehash yet (4/10 = 0.40)

    // Delete middle node (collidingIds[2])
    assert(collisionTable.remove(collidingIds[2]));
    assert(collisionTable.search(collidingIds[2]) == nullptr);
    assert(collisionTable.search(collidingIds[3]) != nullptr);
    assert(collisionTable.search(collidingIds[1]) != nullptr);
    assert(collisionTable.search(collidingIds[0]) != nullptr);

    // Delete first/head node (collidingIds[3])
    assert(collisionTable.remove(collidingIds[3]));
    assert(collisionTable.search(collidingIds[3]) == nullptr);
    assert(collisionTable.search(collidingIds[1]) != nullptr);
    assert(collisionTable.search(collidingIds[0]) != nullptr);

    // Delete last/tail node (collidingIds[0])
    assert(collisionTable.remove(collidingIds[0]));
    assert(collisionTable.search(collidingIds[0]) == nullptr);
    assert(collisionTable.search(collidingIds[1]) != nullptr);
    assert(collisionTable.size() == 1);

    // Delete remaining node
    assert(collisionTable.remove(collidingIds[1]));
    assert(collisionTable.empty());
    assert(!collisionTable.remove(collidingIds[1]));

    // 6. Dynamic resizing (load factor > 0.75) & searching after rehashing
    HashTable resizeTable;
    assert(resizeTable.capacity() == 10);

    // Insert 7 elements -> load factor = 0.70 (no rehash)
    for (int i = 1; i <= 7; ++i) {
        assert(resizeTable.insert(makeEmployee("EMP_" + std::to_string(i), "Emp " + std::to_string(i))));
    }
    assert(resizeTable.capacity() == 10);
    assert(resizeTable.size() == 7);

    // Insert 8th element -> (8/10 = 0.80 > 0.75) triggers rehash to capacity 20
    assert(resizeTable.insert(makeEmployee("EMP_8", "Emp 8")));
    assert(resizeTable.capacity() == 20);
    assert(resizeTable.size() == 8);
    assert(resizeTable.loadFactor() <= HashTable::MAX_LOAD_FACTOR);

    // Insert more to trigger second rehash (16/20 = 0.80 > 0.75 -> capacity 40)
    for (int i = 9; i <= 16; ++i) {
        assert(resizeTable.insert(makeEmployee("EMP_" + std::to_string(i), "Emp " + std::to_string(i))));
    }
    assert(resizeTable.capacity() == 40);
    assert(resizeTable.size() == 16);

    // Verify all 16 employees are still searchable after multiple rehashes
    for (int i = 1; i <= 16; ++i) {
        const std::string id = "EMP_" + std::to_string(i);
        Employee* e = resizeTable.search(id);
        assert(e != nullptr && e->employeeId == id);
    }

    // Display non-empty table
    std::cout << "Sample HashTable display:\n";
    ht.display(std::cout);
    std::cout << "\nAll HashTable tests passed successfully!" << std::endl;

    return 0;
}
