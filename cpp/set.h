#ifndef SET_H
#define SET_H

#include "istructure.h"
#include "slist.h"
#include <cstddef>
#include <string>
#include <vector>

class Set : public IStructure {
private:
    std::string name_;
    std::vector<SList> buckets_;
    std::size_t count_ = 0;
    std::size_t bucketFor(const std::string& value) const;
public:
    explicit Set(std::string name = "", std::size_t capacity = 101);
    bool add(const std::string& value);
    bool remove(const std::string& value);
    bool contains(const std::string& value) const;
    const std::string& name() const { return name_; }
    std::size_t size() const { return count_; }
    std::vector<std::string> values() const;
    void execute(const std::string& cmd, const std::vector<std::string>& tokens) override;
    void print() const override;
    void save(std::ostream& out) const override;
    void load(std::istream& in) override;
    char getType() const override { return 'S'; }
};

#endif
