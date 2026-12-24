#include "stack.h"
#include <cctype>
#include <limits>
#include <string>

namespace {
constexpr long long LIMIT = 2000000000LL;

int precedence(char op) {
    if (op == '~') return 3; // unary minus
    if (op == '*') return 2;
    if (op == '+' || op == '-') return 1;
    return 0;
}

long long apply(long long a, long long b, char op) {
    long long value = 0;
    if (op == '+') value = a + b;
    else if (op == '-') value = a - b;
    else if (op == '*') value = a * b;
    else throw std::runtime_error("Unknown operator");
    if (value < -LIMIT || value > LIMIT) throw std::runtime_error("Intermediate value is out of range");
    return value;
}

void reduce(Stack<long long>& values, Stack<char>& ops) {
    char op = ops.pop();
    if (op == '~') {
        if (values.empty()) throw std::runtime_error("Invalid expression");
        long long v = values.pop();
        values.push(-v);
        return;
    }
    if (values.empty()) throw std::runtime_error("Invalid expression");
    long long right = values.pop();
    if (values.empty()) throw std::runtime_error("Invalid expression");
    long long left = values.pop();
    values.push(apply(left, right, op));
}
}

long long evaluateExpression(const std::string& s) {
    Stack<long long> values;
    Stack<char> ops;
    bool expectValue = true;
    bool sawToken = false;
    std::size_t i = 0;

    while (i < s.size()) {
        if (std::isspace(static_cast<unsigned char>(s[i]))) { ++i; continue; }
        sawToken = true;
        if (std::isdigit(static_cast<unsigned char>(s[i]))) {
            if (!expectValue) throw std::runtime_error("Missing operator");
            long long number = 0;
            while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) {
                int digit = s[i] - '0';
                if (number > (LIMIT - digit) / 10) throw std::runtime_error("Operand is out of range");
                number = number * 10 + digit;
                ++i;
            }
            values.push(number);
            expectValue = false;
            while (!ops.empty() && ops.top() == '~') reduce(values, ops);
            continue;
        }
        char c = s[i++];
        if (c == '(') {
            if (!expectValue) throw std::runtime_error("Missing operator before parenthesis");
            ops.push(c);
        } else if (c == ')') {
            if (expectValue) throw std::runtime_error("Empty or incomplete parentheses");
            while (!ops.empty() && ops.top() != '(') reduce(values, ops);
            if (ops.empty()) throw std::runtime_error("Unmatched closing parenthesis");
            ops.pop();
            while (!ops.empty() && ops.top() == '~') reduce(values, ops);
            expectValue = false;
        } else if (c == '+' || c == '-' || c == '*') {
            if (expectValue) {
                if (c == '+') continue;
                if (c == '-') { ops.push('~'); continue; }
                throw std::runtime_error("Operator without left operand");
            }
            while (!ops.empty() && ops.top() != '(' && precedence(ops.top()) >= precedence(c)) reduce(values, ops);
            ops.push(c);
            expectValue = true;
        } else {
            throw std::runtime_error("Invalid character in expression");
        }
    }
    if (!sawToken || expectValue) throw std::runtime_error("Incomplete expression");
    while (!ops.empty()) {
        if (ops.top() == '(') throw std::runtime_error("Unmatched opening parenthesis");
        reduce(values, ops);
    }
    long long result = values.pop();
    if (!values.empty()) throw std::runtime_error("Invalid expression");
    return result;
}
