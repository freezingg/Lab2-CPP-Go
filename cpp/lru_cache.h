#ifndef LRU_CACHE_H
#define LRU_CACHE_H

#include "istructure.h"

#include <cstddef>
#include <list>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

class LRUCache : public IStructure {
public:
    explicit LRUCache(std::size_t capacity = 1);

    void set(long long key, long long value);
    long long get(long long key);
    std::size_t size() const { return entries_.size(); }
    std::size_t capacity() const { return capacity_; }

    void execute(const std::string& cmd, const std::vector<std::string>& tokens) override;
    void print() const override;
    void save(std::ostream& out) const override;
    void load(std::istream& in) override;
    char getType() const override { return 'C'; }

private:
    using Entry = std::pair<long long, long long>;
    using EntryList = std::list<Entry>;

    std::size_t capacity_;
    // Front = most recently used, back = least recently used.
    EntryList entries_;
    std::unordered_map<long long, EntryList::iterator> index_;
};

#endif
