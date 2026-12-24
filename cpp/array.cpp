#include "array.h"

#include <functional>
#include <iomanip>
#include <iostream>
#include <set>
#include <stdexcept>
#include <utility>

Array::Array(std::string name, std::size_t capacity)
    : name_(std::move(name)), capacity_(capacity) {
    if (capacity_ != 0) data_ = new std::string[capacity_];
}

Array::~Array() {
    delete[] data_;
}

void Array::resize(std::size_t newCapacity) {
    std::string* newData = new std::string[newCapacity];
    for (std::size_t i = 0; i < size_; ++i) newData[i] = data_[i];
    delete[] data_;
    data_ = newData;
    capacity_ = newCapacity;
}

void Array::insertEnd(const std::string& value) {
    if (size_ == capacity_) resize(capacity_ == 0 ? 4 : capacity_ * 2);
    data_[size_++] = value;
}

void Array::removeAt(std::size_t index) {
    if (index >= size_) throw std::out_of_range("Array index is out of range");
    for (std::size_t i = index; i + 1 < size_; ++i) data_[i] = data_[i + 1];
    --size_;
}

std::string Array::get(std::size_t index) const {
    if (index >= size_) throw std::out_of_range("Array index is out of range");
    return data_[index];
}

void Array::set(std::size_t index, const std::string& value) {
    if (index >= size_) throw std::out_of_range("Array index is out of range");
    data_[index] = value;
}

std::vector<std::vector<std::string>> Array::allSubarrays() const {
    std::vector<std::vector<std::string>> result;
    std::vector<std::string> current;
    std::set<std::vector<std::string>> alreadyAdded;

    // Сначала подмножества размера 0, затем 1, 2 и так далее.
    // Такой порядок совпадает с примером из задания: {}, {x}, {y}, {z}, ...
    for (std::size_t wantedSize = 0; wantedSize <= size_; ++wantedSize) {
        std::function<void(std::size_t)> generate = [&](std::size_t start) {
            if (current.size() == wantedSize) {
                if (alreadyAdded.insert(current).second) result.push_back(current);
                return;
            }

            const std::size_t remaining = wantedSize - current.size();
            for (std::size_t i = start; i + remaining <= size_; ++i) {
                current.push_back(data_[i]);
                generate(i + 1);
                current.pop_back();
            }
        };
        generate(0);
    }
    return result;
}

void Array::execute(const std::string& cmd, const std::vector<std::string>& tokens) {
    if (cmd == "ARRADD") {
        if (tokens.size() != 1) throw std::runtime_error("ARRADD expects one element");
        insertEnd(tokens[0]);
        std::cout << "TRUE\n";
    } else if (cmd == "ARRDEL") {
        if (tokens.size() != 1) throw std::runtime_error("ARRDEL expects an index");
        std::size_t index = 0;
        try {
            std::size_t parsed = 0;
            index = std::stoull(tokens[0], &parsed);
            if (parsed != tokens[0].size()) throw std::runtime_error("Invalid index");
        } catch (const std::exception&) {
            throw std::runtime_error("Index must be a non-negative integer");
        }
        removeAt(index);
        std::cout << "TRUE\n";
    } else {
        throw std::runtime_error("Unknown array command");
    }
}

void Array::print() const {
    std::cout << name_ << " = [";
    for (std::size_t i = 0; i < size_; ++i) {
        if (i != 0) std::cout << ", ";
        std::cout << data_[i];
    }
    std::cout << "]\n";
}

void Array::save(std::ostream& out) const {
    out << "ARRAY " << std::quoted(name_) << ' ' << size_;
    for (std::size_t i = 0; i < size_; ++i) out << ' ' << std::quoted(data_[i]);
    out << '\n';
}

void Array::load(std::istream& in) {
    std::size_t count = 0;
    if (!(in >> std::quoted(name_) >> count)) throw std::runtime_error("Invalid array data");

    delete[] data_;
    size_ = 0;
    capacity_ = count > 4 ? count : 4;
    data_ = new std::string[capacity_];

    for (std::size_t i = 0; i < count; ++i) {
        std::string value;
        if (!(in >> std::quoted(value))) throw std::runtime_error("Invalid array element");
        data_[size_++] = value;
    }
}
