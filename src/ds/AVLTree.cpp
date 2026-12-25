#include "ds/AVLTree.hpp"

#include <algorithm>
#include <cstdlib>
#include <iomanip>

AVLTree::AVLTree(AVLKeyMode mode)
    : root_(nullptr), size_(0), mode_(mode) {}

AVLTree::~AVLTree() {
    clear();
}

int AVLTree::compareEmployees(const Employee& a, const Employee& b) const {
    if (mode_ == AVLKeyMode::BY_ID) {
        if (a.employeeId < b.employeeId) return -1;
        if (a.employeeId > b.employeeId) return 1;
        return 0;
    }

    // BY_NAME: primary key is name, secondary tie-breaker is employeeId.
    if (a.name < b.name) return -1;
    if (a.name > b.name) return 1;
    if (a.employeeId < b.employeeId) return -1;
    if (a.employeeId > b.employeeId) return 1;
    return 0;
}

int AVLTree::getHeight(const AVLNode* node) const {
    return node != nullptr ? node->height : 0;
}

void AVLTree::updateHeight(AVLNode* node) {
    if (node != nullptr) {
        node->height = 1 + std::max(getHeight(node->left), getHeight(node->right));
    }
}

int AVLTree::getBalanceFactor(const AVLNode* node) const {
    if (node == nullptr) {
        return 0;
    }
    return getHeight(node->left) - getHeight(node->right);
}

AVLNode* AVLTree::rotateRight(AVLNode* y) {
    AVLNode* x = y->left;
    AVLNode* t2 = x->right;

    x->right = y;
    y->left = t2;

    updateHeight(y);
    updateHeight(x);
    return x;
}

AVLNode* AVLTree::rotateLeft(AVLNode* x) {
    AVLNode* y = x->right;
    AVLNode* t2 = y->left;

    y->left = x;
    x->right = t2;

    updateHeight(x);
    updateHeight(y);
    return y;
}

AVLNode* AVLTree::rotateLeftRight(AVLNode* node) {
    node->left = rotateLeft(node->left);
    return rotateRight(node);
}

AVLNode* AVLTree::rotateRightLeft(AVLNode* node) {
    node->right = rotateRight(node->right);
    return rotateLeft(node);
}

AVLNode* AVLTree::rebalance(AVLNode* node) {
    updateHeight(node);
    const int balance = getBalanceFactor(node);

    // Left-heavy cases
    if (balance > 1) {
        if (getBalanceFactor(node->left) >= 0) {
            return rotateRight(node); // LL case
        }
        return rotateLeftRight(node); // LR case
    }

    // Right-heavy cases
    if (balance < -1) {
        if (getBalanceFactor(node->right) <= 0) {
            return rotateLeft(node); // RR case
        }
        return rotateRightLeft(node); // RL case
    }

    return node;
}

AVLNode* AVLTree::insertNode(AVLNode* node, const Employee& employee, bool& inserted) {
    if (node == nullptr) {
        inserted = true;
        return new AVLNode(employee);
    }

    const int cmp = compareEmployees(employee, node->data);
    if (cmp < 0) {
        node->left = insertNode(node->left, employee, inserted);
    } else if (cmp > 0) {
        node->right = insertNode(node->right, employee, inserted);
    } else {
        inserted = false; // Duplicate key rejected.
        return node;
    }

    return rebalance(node);
}

bool AVLTree::insert(const Employee& employee) {
    bool inserted = false;
    root_ = insertNode(root_, employee, inserted);
    if (inserted) {
        ++size_;
    }
    return inserted;
}

AVLNode* AVLTree::findMinNode(AVLNode* node) const {
    AVLNode* current = node;
    while (current != nullptr && current->left != nullptr) {
        current = current->left;
    }
    return current;
}

AVLNode* AVLTree::removeNode(AVLNode* node, const Employee& key, bool& removed) {
    if (node == nullptr) {
        removed = false;
        return nullptr;
    }

    const int cmp = compareEmployees(key, node->data);
    if (cmp < 0) {
        node->left = removeNode(node->left, key, removed);
    } else if (cmp > 0) {
        node->right = removeNode(node->right, key, removed);
    } else {
        removed = true;

        // Case 1 & 2: Leaf or single child
        if (node->left == nullptr || node->right == nullptr) {
            AVLNode* child = (node->left != nullptr) ? node->left : node->right;
            delete node;
            return child;
        }

        // Case 3: Two children -> replace with inorder successor (smallest in right subtree)
        AVLNode* successor = findMinNode(node->right);
        node->data = successor->data;
        bool dummyRemoved = false;
        node->right = removeNode(node->right, successor->data, dummyRemoved);
    }

    return rebalance(node);
}

bool AVLTree::remove(const Employee& employee) {
    bool removed = false;
    root_ = removeNode(root_, employee, removed);
    if (removed) {
        --size_;
    }
    return removed;
}

bool AVLTree::removeById(const std::string& employeeId) {
    if (mode_ == AVLKeyMode::BY_ID) {
        Employee key;
        key.employeeId = employeeId;
        return remove(key);
    }

    const Employee* existing = searchById(employeeId);
    if (existing == nullptr) {
        return false;
    }
    Employee copy = *existing;
    return remove(copy);
}

AVLNode* AVLTree::searchNodeById(AVLNode* node, const std::string& employeeId) const {
    if (node == nullptr) {
        return nullptr;
    }

    if (mode_ == AVLKeyMode::BY_ID) {
        if (employeeId == node->data.employeeId) {
            return node;
        }
        if (employeeId < node->data.employeeId) {
            return searchNodeById(node->left, employeeId);
        }
        return searchNodeById(node->right, employeeId);
    }

    // In BY_NAME mode, search both subtrees by employeeId.
    if (node->data.employeeId == employeeId) {
        return node;
    }
    AVLNode* foundLeft = searchNodeById(node->left, employeeId);
    if (foundLeft != nullptr) {
        return foundLeft;
    }
    return searchNodeById(node->right, employeeId);
}

Employee* AVLTree::searchById(const std::string& employeeId) {
    AVLNode* found = searchNodeById(root_, employeeId);
    return found != nullptr ? &found->data : nullptr;
}

const Employee* AVLTree::searchById(const std::string& employeeId) const {
    const AVLNode* found = searchNodeById(root_, employeeId);
    return found != nullptr ? &found->data : nullptr;
}

void AVLTree::searchNodesByName(
    const AVLNode* node,
    const std::string& name,
    std::ostream& os,
    bool& found) const {
    if (node == nullptr) {
        return;
    }

    if (mode_ == AVLKeyMode::BY_NAME) {
        if (name <= node->data.name) {
            searchNodesByName(node->left, name, os, found);
        }
        if (node->data.name == name) {
            found = true;
            os << node->data.employeeId << " | " << node->data.name
               << " | " << node->data.department
               << " | " << node->data.designation
               << " | " << std::fixed << std::setprecision(2) << node->data.salary << '\n';
        }
        if (name >= node->data.name) {
            searchNodesByName(node->right, name, os, found);
        }
        return;
    }

    // In BY_ID mode, scan in-order for matching names.
    searchNodesByName(node->left, name, os, found);
    if (node->data.name == name) {
        found = true;
        os << node->data.employeeId << " | " << node->data.name
           << " | " << node->data.department
           << " | " << node->data.designation
           << " | " << std::fixed << std::setprecision(2) << node->data.salary << '\n';
    }
    searchNodesByName(node->right, name, os, found);
}

void AVLTree::searchByName(const std::string& name, std::ostream& os) const {
    bool found = false;
    searchNodesByName(root_, name, os, found);
    if (!found) {
        os << "No employees found with name: " << name << '\n';
    }
}

void AVLTree::inorderTraversal(const AVLNode* node, std::ostream& os) const {
    if (node == nullptr) {
        return;
    }
    inorderTraversal(node->left, os);
    os << node->data.employeeId << " | " << node->data.name
       << " | " << node->data.department
       << " | " << std::fixed << std::setprecision(2) << node->data.salary << '\n';
    inorderTraversal(node->right, os);
}

void AVLTree::preorderTraversal(const AVLNode* node, std::ostream& os) const {
    if (node == nullptr) {
        return;
    }
    os << node->data.employeeId << " (" << node->data.name << ", h=" << node->height << ")\n";
    preorderTraversal(node->left, os);
    preorderTraversal(node->right, os);
}

void AVLTree::postorderTraversal(const AVLNode* node, std::ostream& os) const {
    if (node == nullptr) {
        return;
    }
    postorderTraversal(node->left, os);
    postorderTraversal(node->right, os);
    os << node->data.employeeId << " (" << node->data.name << ", h=" << node->height << ")\n";
}

void AVLTree::inorder(std::ostream& os) const {
    if (root_ == nullptr) {
        os << "[Empty AVL Tree]\n";
        return;
    }
    inorderTraversal(root_, os);
}

void AVLTree::preorder(std::ostream& os) const {
    if (root_ == nullptr) {
        os << "[Empty AVL Tree]\n";
        return;
    }
    preorderTraversal(root_, os);
}

void AVLTree::postorder(std::ostream& os) const {
    if (root_ == nullptr) {
        os << "[Empty AVL Tree]\n";
        return;
    }
    postorderTraversal(root_, os);
}

int AVLTree::height() const {
    return getHeight(root_);
}

bool AVLTree::isSubtreeBalanced(const AVLNode* node) const {
    if (node == nullptr) {
        return true;
    }
    const int bf = getBalanceFactor(node);
    if (std::abs(bf) > 1) {
        return false;
    }
    return isSubtreeBalanced(node->left) && isSubtreeBalanced(node->right);
}

bool AVLTree::isBalanced() const {
    return isSubtreeBalanced(root_);
}

void AVLTree::destroyTree(AVLNode* node) {
    if (node == nullptr) {
        return;
    }
    destroyTree(node->left);
    destroyTree(node->right);
    delete node;
}

void AVLTree::clear() {
    destroyTree(root_);
    root_ = nullptr;
    size_ = 0;
}

bool AVLTree::empty() const {
    return size_ == 0;
}

std::size_t AVLTree::size() const {
    return size_;
}

AVLKeyMode AVLTree::keyMode() const {
    return mode_;
}

const AVLNode* AVLTree::root() const {
    return root_;
}
