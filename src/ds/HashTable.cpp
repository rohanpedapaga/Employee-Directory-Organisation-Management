#include "ds/HashTable.hpp"

#include <iomanip>

HashTable::HashTable(std::size_t initialCapacity)
    : buckets_(nullptr),
      capacity_(initialCapacity > 0 ? initialCapacity : INITIAL_CAPACITY),
      size_(0) {
    buckets_ = new HashNode*[capacity_]();
}

HashTable::~HashTable() {
    clear();
    delete[] buckets_;
    buckets_ = nullptr;
}

std::size_t HashTable::computeHash(const std::string& key, std::size_t modCapacity) const {
    // FNV-1a 64-bit hash for uniform key distribution across buckets.
    std::size_t hash = 14695981039346656037ULL;
    for (unsigned char ch : key) {
        hash ^= static_cast<std::size_t>(ch);
        hash *= 1099511628211ULL;
    }
    return hash % modCapacity;
}

std::size_t HashTable::bucketIndex(const std::string& employeeId) const {
    return computeHash(employeeId, capacity_);
}

HashTable::HashNode* HashTable::findNode(const std::string& employeeId, std::size_t index) const {
    HashNode* current = buckets_[index];
    while (current != nullptr) {
        if (current->data.employeeId == employeeId) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

bool HashTable::insert(const Employee& employee) {
    std::size_t index = bucketIndex(employee.employeeId);
    if (findNode(employee.employeeId, index) != nullptr) {
        return false; // Duplicate employeeId rejected.
    }

    // Rehash before insertion if adding this element would exceed MAX_LOAD_FACTOR.
    if (static_cast<double>(size_ + 1) / static_cast<double>(capacity_) > MAX_LOAD_FACTOR) {
        rehash();
        index = bucketIndex(employee.employeeId);
    }

    HashNode* newNode = new HashNode(employee, buckets_[index]);
    buckets_[index] = newNode;
    ++size_;
    return true;
}

Employee* HashTable::search(const std::string& employeeId) {
    if (size_ == 0) {
        return nullptr;
    }
    const std::size_t index = bucketIndex(employeeId);
    HashNode* node = findNode(employeeId, index);
    return node != nullptr ? &node->data : nullptr;
}

const Employee* HashTable::search(const std::string& employeeId) const {
    if (size_ == 0) {
        return nullptr;
    }
    const std::size_t index = bucketIndex(employeeId);
    const HashNode* node = findNode(employeeId, index);
    return node != nullptr ? &node->data : nullptr;
}

bool HashTable::update(const Employee& employee) {
    if (size_ == 0) {
        return false;
    }
    const std::size_t index = bucketIndex(employee.employeeId);
    HashNode* node = findNode(employee.employeeId, index);
    if (node == nullptr) {
        return false;
    }
    node->data = employee;
    return true;
}

bool HashTable::remove(const std::string& employeeId) {
    if (size_ == 0) {
        return false;
    }

    const std::size_t index = bucketIndex(employeeId);
    HashNode* current = buckets_[index];
    HashNode* prev = nullptr;

    while (current != nullptr) {
        if (current->data.employeeId == employeeId) {
            if (prev == nullptr) {
                // Deleting the first node in the bucket.
                buckets_[index] = current->next;
            } else {
                // Deleting a middle or last node in the bucket.
                prev->next = current->next;
            }
            delete current;
            --size_;
            return true;
        }
        prev = current;
        current = current->next;
    }

    return false;
}

void HashTable::rehash() {
    const std::size_t newCapacity = capacity_ * 2;
    HashNode** newBuckets = new HashNode*[newCapacity]();

    for (std::size_t i = 0; i < capacity_; ++i) {
        HashNode* current = buckets_[i];
        while (current != nullptr) {
            HashNode* nextNode = current->next;
            const std::size_t newIndex = computeHash(current->data.employeeId, newCapacity);
            current->next = newBuckets[newIndex];
            newBuckets[newIndex] = current;
            current = nextNode;
        }
        buckets_[i] = nullptr;
    }

    delete[] buckets_;
    buckets_ = newBuckets;
    capacity_ = newCapacity;
}

void HashTable::clear() {
    for (std::size_t i = 0; i < capacity_; ++i) {
        HashNode* current = buckets_[i];
        while (current != nullptr) {
            HashNode* nextNode = current->next;
            delete current;
            current = nextNode;
        }
        buckets_[i] = nullptr;
    }
    size_ = 0;
}

void HashTable::display(std::ostream& os) const {
    os << "=== HashTable (size=" << size_
       << ", capacity=" << capacity_
       << ", loadFactor=" << std::fixed << std::setprecision(2) << loadFactor() << ") ===\n";
    if (size_ == 0) {
        os << "[Empty]\n";
        return;
    }
    for (std::size_t i = 0; i < capacity_; ++i) {
        os << "Bucket[" << i << "]: ";
        HashNode* current = buckets_[i];
        if (current == nullptr) {
            os << "null\n";
            continue;
        }
        while (current != nullptr) {
            os << "[" << current->data.employeeId << " | " << current->data.name << "]";
            if (current->next != nullptr) {
                os << " -> ";
            }
            current = current->next;
        }
        os << '\n';
    }
}

std::size_t HashTable::size() const {
    return size_;
}

std::size_t HashTable::capacity() const {
    return capacity_;
}

bool HashTable::empty() const {
    return size_ == 0;
}

double HashTable::loadFactor() const {
    return static_cast<double>(size_) / static_cast<double>(capacity_);
}
