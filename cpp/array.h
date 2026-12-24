#ifndef ARRAY_H
#define ARRAY_H

#include "istructure.h"

#include <cstddef>
#include <string>
#include <vector>

class Array : public IStructure {
private:
    std::string name_;
    std::string* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;

    void resize(std::size_t newCapacity);

public:
    explicit Array(std::string name = "", std::size_t capacity = 4);
    Array(const Array&) = delete;
    Array& operator=(const Array&) = delete;
    ~Array() override;

    const std::string& name() const { return name_; }
    std::size_t length() const { return size_; }
    void insertEnd(const std::string& value);
    void removeAt(std::size_t index);
    std::string get(std::size_t index) const;
    void set(std::size_t index, const std::string& value);

    // Возвращает все различные подмножества массива.
    std::vector<std::vector<std::string>> allSubarrays() const;

    void execute(const std::string& cmd, const std::vector<std::string>& tokens) override;
    void print() const override;
    void save(std::ostream& out) const override;
    void load(std::istream& in) override;
    char getType() const override { return 'A'; }
};

#endif
