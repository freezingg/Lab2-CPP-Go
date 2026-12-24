#ifndef TREE_H
#define TREE_H

#include <memory>
#include <vector>

// Бинарное дерево поиска для задания «Вывод развилок».
class BinarySearchTree {
private:
    struct Node {
        int value;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;

        explicit Node(int v) : value(v) {}
    };

    std::unique_ptr<Node> root_;

public:
    // Повторяющиеся значения не добавляются: в дереве хранится один узел на ключ.
    void insert(int value);

    // Возвращает значения всех узлов, у которых есть оба ребёнка,
    // в порядке возрастания.
    std::vector<int> verticesWithTwoChildren() const;
};

#endif
