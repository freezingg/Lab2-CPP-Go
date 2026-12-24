#ifndef SLIST_H
#define SLIST_H

#include <string>

class SList {
private:
    struct Node {
        std::string value;
        Node* next;
        explicit Node(const std::string& v, Node* n = nullptr) : value(v), next(n) {}
    };
    Node* head_ = nullptr;
public:
    SList() = default;
    SList(const SList&) = delete;
    SList& operator=(const SList&) = delete;
    ~SList();
    bool contains(const std::string& value) const;
    bool add(const std::string& value);
    bool remove(const std::string& value);
    void forEach(void (*fn)(const std::string&, void*), void* context) const;
};

#endif
