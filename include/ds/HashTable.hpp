#ifndef HASH_TABLE_HPP
#define HASH_TABLE_HPP

#include "models/Employee.hpp"

#include <cstddef>
#include <iostream>
#include <string>

class HashTable {
public:
    static constexpr std::size_t INITIAL_CAPACITY = 10;
    static constexpr double MAX_LOAD_FACTOR = 0.75;

    explicit HashTable(std::size_t initialCapacity = INITIAL_CAPACITY);
    ~HashTable();

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    bool insert(const Employee& employee);
    Employee* search(const std::string& employeeId);
    const Employee* search(const std::string& employeeId) const;
    bool update(const Employee& employee);
    bool remove(const std::string& employeeId);

    void clear();
    void display(std::ostream& os = std::cout) const;

    std::size_t size() const;
    std::size_t capacity() const;
    bool empty() const;
    double loadFactor() const;
    std::size_t bucketIndex(const std::string& employeeId) const;

private:
    struct HashNode {
        Employee data;
        HashNode* next;

        explicit HashNode(const Employee& emp, HashNode* nextNode = nullptr)
            : data(emp), next(nextNode) {}
    };

    std::size_t computeHash(const std::string& key, std::size_t modCapacity) const;
    HashNode* findNode(const std::string& employeeId, std::size_t index) const;
    void rehash();

    HashNode** buckets_;
    std::size_t capacity_;
    std::size_t size_;
};

#endif // HASH_TABLE_HPP
