#include "tree.h"

#include <algorithm>

void BinarySearchTree::insert(int value) {
    std::unique_ptr<Node>* current = &root_;

    while (*current) {
        if (value < (*current)->value) {
            current = &((*current)->left);
        } else if (value > (*current)->value) {
            current = &((*current)->right);
        } else {
            return; // Такой ключ уже есть в дереве.
        }
    }

    *current = std::make_unique<Node>(value);
}

std::vector<int> BinarySearchTree::verticesWithTwoChildren() const {
    std::vector<int> result;
    std::vector<const Node*> stack;
    const Node* current = root_.get();

    // Симметричный обход BST сразу даёт значения в возрастающем порядке.
    while (current || !stack.empty()) {
        while (current) {
            stack.push_back(current);
            current = current->left.get();
        }

        current = stack.back();
        stack.pop_back();

        if (current->left && current->right) {
            result.push_back(current->value);
        }

        current = current->right.get();
    }

    return result;
}
