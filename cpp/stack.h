#ifndef STACK_H
#define STACK_H

#include <stdexcept>

template <typename T>
class Stack {
private:
    struct Node {
        T value;
        Node* next;
        explicit Node(const T& v, Node* n = nullptr) : value(v), next(n) {}
    };
    Node* top_ = nullptr;

public:
    Stack() = default;
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;
    ~Stack() { clear(); }

    bool empty() const { return top_ == nullptr; }
    void push(const T& value) { top_ = new Node(value, top_); }
    T pop() {
        if (empty()) throw std::runtime_error("Stack is empty");
        Node* old = top_;
        T value = old->value;
        top_ = old->next;
        delete old;
        return value;
    }
    const T& top() const {
        if (empty()) throw std::runtime_error("Stack is empty");
        return top_->value;
    }
    void clear() { while (top_) { Node* old = top_; top_ = top_->next; delete old; } }
};

long long evaluateExpression(const std::string& expression);

#endif
