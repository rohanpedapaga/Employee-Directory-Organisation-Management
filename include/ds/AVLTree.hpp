#ifndef AVL_TREE_HPP
#define AVL_TREE_HPP

#include "models/Employee.hpp"

#include <cstddef>
#include <iostream>
#include <string>

enum class AVLKeyMode {
    BY_ID,
    BY_NAME
};

struct AVLNode {
    Employee data;
    AVLNode* left;
    AVLNode* right;
    int height;

    explicit AVLNode(const Employee& emp)
        : data(emp), left(nullptr), right(nullptr), height(1) {}
};

class AVLTree {
public:
    explicit AVLTree(AVLKeyMode mode = AVLKeyMode::BY_ID);
    ~AVLTree();

    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    bool insert(const Employee& employee);
    bool remove(const Employee& employee);
    bool removeById(const std::string& employeeId);

    Employee* searchById(const std::string& employeeId);
    const Employee* searchById(const std::string& employeeId) const;
    void searchByName(const std::string& name, std::ostream& os = std::cout) const;

    void inorder(std::ostream& os = std::cout) const;
    void preorder(std::ostream& os = std::cout) const;
    void postorder(std::ostream& os = std::cout) const;

    int height() const;
    bool isBalanced() const;
    void clear();
    bool empty() const;
    std::size_t size() const;
    AVLKeyMode keyMode() const;
    const AVLNode* root() const;

private:
    int compareEmployees(const Employee& a, const Employee& b) const;

    int getHeight(const AVLNode* node) const;
    void updateHeight(AVLNode* node);
    int getBalanceFactor(const AVLNode* node) const;

    AVLNode* rotateRight(AVLNode* y);
    AVLNode* rotateLeft(AVLNode* x);
    AVLNode* rotateLeftRight(AVLNode* node);
    AVLNode* rotateRightLeft(AVLNode* node);
    AVLNode* rebalance(AVLNode* node);

    AVLNode* insertNode(AVLNode* node, const Employee& employee, bool& inserted);
    AVLNode* findMinNode(AVLNode* node) const;
    AVLNode* removeNode(AVLNode* node, const Employee& key, bool& removed);

    AVLNode* searchNodeById(AVLNode* node, const std::string& employeeId) const;
    void searchNodesByName(const AVLNode* node, const std::string& name, std::ostream& os, bool& found) const;

    void inorderTraversal(const AVLNode* node, std::ostream& os) const;
    void preorderTraversal(const AVLNode* node, std::ostream& os) const;
    void postorderTraversal(const AVLNode* node, std::ostream& os) const;

    bool isSubtreeBalanced(const AVLNode* node) const;
    void destroyTree(AVLNode* node);

    AVLNode* root_;
    std::size_t size_;
    AVLKeyMode mode_;
};

#endif // AVL_TREE_HPP
