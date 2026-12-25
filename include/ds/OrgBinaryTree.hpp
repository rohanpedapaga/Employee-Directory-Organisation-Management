#ifndef ORG_BINARY_TREE_HPP
#define ORG_BINARY_TREE_HPP

#include "models/Employee.hpp"

#include <cstddef>
#include <iostream>
#include <optional>
#include <string>

struct OrgNode {
    std::string employeeId;
    std::string name;
    std::string designation;
    OrgNode* firstChild;
    OrgNode* nextSibling;
    OrgNode* parent;

    OrgNode(const std::string& id, const std::string& empName, const std::string& empDesignation = "")
        : employeeId(id),
          name(empName),
          designation(empDesignation),
          firstChild(nullptr),
          nextSibling(nullptr),
          parent(nullptr) {}
};

class OrgBinaryTree {
public:
    OrgBinaryTree();
    ~OrgBinaryTree();

    OrgBinaryTree(const OrgBinaryTree&) = delete;
    OrgBinaryTree& operator=(const OrgBinaryTree&) = delete;

    bool insertEmployee(
        const std::string& employeeId,
        const std::string& name,
        const std::optional<std::string>& managerId = std::nullopt,
        const std::string& designation = "");
    bool insertEmployee(const Employee& employee);

    bool assignManager(const std::string& employeeId, const std::string& managerId);
    bool changeManager(
        const std::string& employeeId,
        const std::optional<std::string>& newManagerId);

    OrgNode* searchById(const std::string& employeeId);
    const OrgNode* searchById(const std::string& employeeId) const;

    bool removeEmployee(
        const std::string& employeeId,
        const std::optional<std::string>& reassignReportsToId = std::nullopt);

    void displayHierarchy(std::ostream& os = std::cout) const;
    void displayDirectReports(const std::string& managerId, std::ostream& os = std::cout) const;
    void displayAllDescendants(const std::string& managerId, std::ostream& os = std::cout) const;
    void displayManagerChain(const std::string& employeeId, std::ostream& os = std::cout) const;

    void clear();
    bool empty() const;
    std::size_t size() const;

private:
    OrgNode* findNode(OrgNode* current, const std::string& employeeId) const;
    bool isDescendant(const OrgNode* ancestor, const OrgNode* target) const;

    void attachAsTopLevel(OrgNode* node);
    void attachAsChild(OrgNode* manager, OrgNode* child);
    void detachNode(OrgNode* node);

    void printNodeLabel(const OrgNode* node, std::ostream& os) const;
    void displayChildrenTree(const OrgNode* firstChild, const std::string& prefix, std::ostream& os) const;
    void destroySubtree(OrgNode* node);

    OrgNode* root_;
    std::size_t size_;
};

#endif // ORG_BINARY_TREE_HPP
