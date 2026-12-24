#include "set.h"
#include <functional>
#include <iomanip>
#include <iostream>
#include <stdexcept>

Set::Set(std::string name, std::size_t capacity)
    : name_(std::move(name)), buckets_(capacity ? capacity : 101) {}

std::size_t Set::bucketFor(const std::string& value) const {
    return std::hash<std::string>{}(value) % buckets_.size();
}

bool Set::add(const std::string& value) {
    if (!buckets_[bucketFor(value)].add(value)) return false;
    ++count_;
    return true;
}

bool Set::remove(const std::string& value) {
    if (!buckets_[bucketFor(value)].remove(value)) return false;
    --count_;
    return true;
}

bool Set::contains(const std::string& value) const {
    return buckets_[bucketFor(value)].contains(value);
}

std::vector<std::string> Set::values() const {
    std::vector<std::string> result;
    result.reserve(count_);
    for (const auto& bucket : buckets_) {
        bucket.forEach([](const std::string& value, void* context) {
            static_cast<std::vector<std::string>*>(context)->push_back(value);
        }, &result);
    }
    return result;
}

void Set::execute(const std::string& cmd, const std::vector<std::string>& tokens) {
    if (tokens.size() != 1) throw std::runtime_error("Expected one value");
    bool result = false;
    if (cmd == "SETADD") result = add(tokens[0]);
    else if (cmd == "SETDEL") result = remove(tokens[0]);
    else if (cmd == "SET_AT") result = contains(tokens[0]);
    else throw std::runtime_error("Unknown set command");
    std::cout << (result ? "TRUE" : "FALSE") << '\n';
}

void Set::print() const {
    std::cout << name_ << " { ";
    struct PrintState { bool first; std::ostream* out; } state{true, &std::cout};
    for (const auto& bucket : buckets_) {
        bucket.forEach([](const std::string& value, void* ctx) {
            auto* st = static_cast<PrintState*>(ctx);
            if (!st->first) *st->out << ", ";
            *st->out << value;
            st->first = false;
        }, &state);
    }
    std::cout << " }\n";
}

void Set::save(std::ostream& out) const {
    out << "SET " << std::quoted(name_) << ' ' << count_;
    for (const auto& bucket : buckets_) {
        bucket.forEach([](const std::string& value, void* ctx) {
            *static_cast<std::ostream*>(ctx) << ' ' << std::quoted(value);
        }, &out);
    }
    out << '\n';
}

void Set::load(std::istream& in) {
    std::size_t n = 0;
    if (!(in >> std::quoted(name_) >> n)) throw std::runtime_error("Invalid set data");
    for (auto& bucket : buckets_) { (void)bucket; }
    count_ = 0;
    for (std::size_t i = 0; i < n; ++i) {
        std::string value;
        if (!(in >> std::quoted(value))) throw std::runtime_error("Invalid set element");
        add(value);
    }
}
