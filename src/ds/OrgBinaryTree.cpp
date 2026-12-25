#include "ds/OrgBinaryTree.hpp"

OrgBinaryTree::OrgBinaryTree()
    : root_(nullptr), size_(0) {}

OrgBinaryTree::~OrgBinaryTree() {
    clear();
}

OrgNode* OrgBinaryTree::findNode(OrgNode* current, const std::string& employeeId) const {
    if (current == nullptr) {
        return nullptr;
    }
    if (current->employeeId == employeeId) {
        return current;
    }

    OrgNode* foundInChild = findNode(current->firstChild, employeeId);
    if (foundInChild != nullptr) {
        return foundInChild;
    }
    return findNode(current->nextSibling, employeeId);
}

bool OrgBinaryTree::isDescendant(const OrgNode* ancestor, const OrgNode* target) const {
    const OrgNode* current = target;
    while (current != nullptr) {
        if (current == ancestor) {
            return true;
        }
        current = current->parent;
    }
    return false;
}

void OrgBinaryTree::attachAsTopLevel(OrgNode* node) {
    node->parent = nullptr;
    node->nextSibling = nullptr;

    if (root_ == nullptr) {
        root_ = node;
        return;
    }

    OrgNode* tail = root_;
    while (tail->nextSibling != nullptr) {
        tail = tail->nextSibling;
    }
    tail->nextSibling = node;
}

void OrgBinaryTree::attachAsChild(OrgNode* manager, OrgNode* child) {
    child->parent = manager;
    child->nextSibling = nullptr;

    if (manager->firstChild == nullptr) {
        manager->firstChild = child;
        return;
    }

    OrgNode* tail = manager->firstChild;
    while (tail->nextSibling != nullptr) {
        tail = tail->nextSibling;
    }
    tail->nextSibling = child;
}

void OrgBinaryTree::detachNode(OrgNode* node) {
    if (node == nullptr) {
        return;
    }

    if (node->parent == nullptr) {
        // Node is in the top-level sibling list starting at root_.
        if (root_ == node) {
            root_ = node->nextSibling;
        } else {
            OrgNode* prev = root_;
            while (prev != nullptr && prev->nextSibling != node) {
                prev = prev->nextSibling;
            }
            if (prev != nullptr) {
                prev->nextSibling = node->nextSibling;
            }
        }
    } else {
        OrgNode* mgr = node->parent;
        if (mgr->firstChild == node) {
            mgr->firstChild = node->nextSibling;
        } else {
            OrgNode* prev = mgr->firstChild;
            while (prev != nullptr && prev->nextSibling != node) {
                prev = prev->nextSibling;
            }
            if (prev != nullptr) {
                prev->nextSibling = node->nextSibling;
            }
        }
    }

    node->parent = nullptr;
    node->nextSibling = nullptr;
}

bool OrgBinaryTree::insertEmployee(
    const std::string& employeeId,
    const std::string& name,
    const std::optional<std::string>& managerId,
    const std::string& designation) {
    if (employeeId.empty() || name.empty()) {
        return false;
    }
    if (findNode(root_, employeeId) != nullptr) {
        return false; // Duplicate employee ID.
    }

    OrgNode* managerNode = nullptr;
    if (managerId.has_value()) {
        if (*managerId == employeeId) {
            return false; // Employee cannot manage themselves.
        }
        managerNode = findNode(root_, *managerId);
        if (managerNode == nullptr) {
            return false; // Invalid manager ID.
        }
    }

    OrgNode* newNode = new OrgNode(employeeId, name, designation);
    if (managerNode == nullptr) {
        attachAsTopLevel(newNode);
    } else {
        attachAsChild(managerNode, newNode);
    }

    ++size_;
    return true;
}

bool OrgBinaryTree::insertEmployee(const Employee& employee) {
    return insertEmployee(employee.employeeId, employee.name, employee.managerId, employee.designation);
}

bool OrgBinaryTree::assignManager(const std::string& employeeId, const std::string& managerId) {
    if (employeeId == managerId) {
        return false; // Self-management is invalid.
    }

    OrgNode* empNode = findNode(root_, employeeId);
    OrgNode* mgrNode = findNode(root_, managerId);
    if (empNode == nullptr || mgrNode == nullptr) {
        return false;
    }

    // Prevent circular reporting: mgrNode cannot be empNode or a descendant of empNode.
    if (isDescendant(empNode, mgrNode)) {
        return false;
    }

    if (empNode->parent == mgrNode) {
        return true; // Already reporting to this manager.
    }

    detachNode(empNode);
    attachAsChild(mgrNode, empNode);
    return true;
}

bool OrgBinaryTree::changeManager(
    const std::string& employeeId,
    const std::optional<std::string>& newManagerId) {
    if (newManagerId.has_value()) {
        return assignManager(employeeId, *newManagerId);
    }

    OrgNode* empNode = findNode(root_, employeeId);
    if (empNode == nullptr) {
        return false;
    }

    if (empNode->parent == nullptr) {
        return true; // Already has no manager.
    }

    detachNode(empNode);
    attachAsTopLevel(empNode);
    return true;
}

OrgNode* OrgBinaryTree::searchById(const std::string& employeeId) {
    return findNode(root_, employeeId);
}

const OrgNode* OrgBinaryTree::searchById(const std::string& employeeId) const {
    return findNode(root_, employeeId);
}

bool OrgBinaryTree::removeEmployee(
    const std::string& employeeId,
    const std::optional<std::string>& reassignReportsToId) {
    OrgNode* target = findNode(root_, employeeId);
    if (target == nullptr) {
        return false;
    }

    // If the employee has direct reports, require an explicit valid reassignment target.
    if (target->firstChild != nullptr) {
        if (!reassignReportsToId.has_value() || *reassignReportsToId == employeeId) {
            return false;
        }

        OrgNode* newManager = findNode(root_, *reassignReportsToId);
        if (newManager == nullptr) {
            return false;
        }

        // If the replacement manager is inside target's subtree, promote them first
        // to target's parent level so no circularity or orphaned subtree occurs.
        if (isDescendant(target, newManager)) {
            OrgNode* targetParent = target->parent;
            detachNode(newManager);
            if (targetParent == nullptr) {
                attachAsTopLevel(newManager);
            } else {
                attachAsChild(targetParent, newManager);
            }
        }

        // Reassign all remaining direct reports of target to newManager.
        while (target->firstChild != nullptr) {
            OrgNode* child = target->firstChild;
            detachNode(child);
            attachAsChild(newManager, child);
        }
    }

    detachNode(target);
    delete target;
    --size_;
    return true;
}

void OrgBinaryTree::printNodeLabel(const OrgNode* node, std::ostream& os) const {
    os << node->employeeId << " " << node->name;
    if (!node->designation.empty()) {
        os << " (" << node->designation << ")";
    }
}

void OrgBinaryTree::displayChildrenTree(
    const OrgNode* firstChild,
    const std::string& prefix,
    std::ostream& os) const {
    const OrgNode* child = firstChild;
    while (child != nullptr) {
        const bool isLast = (child->nextSibling == nullptr);
        os << prefix << (isLast ? "└── " : "├── ");
        printNodeLabel(child, os);
        os << '\n';

        if (child->firstChild != nullptr) {
            displayChildrenTree(child->firstChild, prefix + (isLast ? "    " : "│   "), os);
        }

        child = child->nextSibling;
    }
}

void OrgBinaryTree::displayHierarchy(std::ostream& os) const {
    if (root_ == nullptr) {
        os << "[Empty organisation hierarchy]\n";
        return;
    }

    const OrgNode* topNode = root_;
    while (topNode != nullptr) {
        printNodeLabel(topNode, os);
        os << '\n';
        if (topNode->firstChild != nullptr) {
            os << "│\n";
            displayChildrenTree(topNode->firstChild, "", os);
        }
        topNode = topNode->nextSibling;
        if (topNode != nullptr) {
            os << '\n';
        }
    }
}

void OrgBinaryTree::displayDirectReports(const std::string& managerId, std::ostream& os) const {
    const OrgNode* manager = findNode(root_, managerId);
    if (manager == nullptr) {
        os << "Manager not found: " << managerId << '\n';
        return;
    }

    os << "Direct reports of " << manager->employeeId << " (" << manager->name << "):\n";
    if (manager->firstChild == nullptr) {
        os << "  [No direct reports]\n";
        return;
    }

    const OrgNode* child = manager->firstChild;
    while (child != nullptr) {
        os << "  - " << child->employeeId << " (" << child->name << ")\n";
        child = child->nextSibling;
    }
}

void OrgBinaryTree::displayAllDescendants(const std::string& managerId, std::ostream& os) const {
    const OrgNode* manager = findNode(root_, managerId);
    if (manager == nullptr) {
        os << "Manager not found: " << managerId << '\n';
        return;
    }

    os << "All descendants of " << manager->employeeId << " (" << manager->name << "):\n";
    if (manager->firstChild == nullptr) {
        os << "  [No descendants]\n";
        return;
    }

    displayChildrenTree(manager->firstChild, "", os);
}

void OrgBinaryTree::displayManagerChain(const std::string& employeeId, std::ostream& os) const {
    const OrgNode* current = findNode(root_, employeeId);
    if (current == nullptr) {
        os << "Employee not found: " << employeeId << '\n';
        return;
    }

    os << "Manager chain for " << current->employeeId << " (" << current->name << "): ";
    if (current->parent == nullptr) {
        os << current->employeeId << " (No manager / Top-level)\n";
        return;
    }

    while (current != nullptr) {
        os << current->employeeId << " (" << current->name << ")";
        if (current->parent != nullptr) {
            os << " -> ";
        }
        current = current->parent;
    }
    os << '\n';
}

void OrgBinaryTree::destroySubtree(OrgNode* node) {
    if (node == nullptr) {
        return;
    }
    destroySubtree(node->firstChild);
    destroySubtree(node->nextSibling);
    delete node;
}

void OrgBinaryTree::clear() {
    destroySubtree(root_);
    root_ = nullptr;
    size_ = 0;
}

bool OrgBinaryTree::empty() const {
    return size_ == 0;
}

std::size_t OrgBinaryTree::size() const {
    return size_;
}
