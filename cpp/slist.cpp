#include "slist.h"

SList::~SList() {
    while (head_) { Node* old = head_; head_ = head_->next; delete old; }
}

bool SList::contains(const std::string& value) const {
    for (Node* p = head_; p; p = p->next) if (p->value == value) return true;
    return false;
}

bool SList::add(const std::string& value) {
    if (contains(value)) return false;
    head_ = new Node(value, head_);
    return true;
}

bool SList::remove(const std::string& value) {
    Node** link = &head_;
    while (*link) {
        if ((*link)->value == value) {
            Node* old = *link;
            *link = old->next;
            delete old;
            return true;
        }
        link = &((*link)->next);
    }
    return false;
}

void SList::forEach(void (*fn)(const std::string&, void*), void* context) const {
    for (Node* p = head_; p; p = p->next) fn(p->value, context);
}
