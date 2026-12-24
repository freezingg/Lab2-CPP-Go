#include "lru_cache.h"

#include <iomanip>
#include <iostream>
#include <stdexcept>

LRUCache::LRUCache(std::size_t capacity) : capacity_(capacity) {
    if (capacity_ == 0) {
        throw std::invalid_argument("LRU cache capacity must be greater than zero");
    }
}

void LRUCache::set(long long key, long long value) {
    const auto found = index_.find(key);
    if (found != index_.end()) {
        found->second->second = value;
        entries_.splice(entries_.begin(), entries_, found->second);
        found->second = entries_.begin();
        return;
    }

    if (entries_.size() == capacity_) {
        const long long leastUsedKey = entries_.back().first;
        index_.erase(leastUsedKey);
        entries_.pop_back();
    }

    entries_.emplace_front(key, value);
    index_[key] = entries_.begin();
}

long long LRUCache::get(long long key) {
    const auto found = index_.find(key);
    if (found == index_.end()) return -1;

    entries_.splice(entries_.begin(), entries_, found->second);
    found->second = entries_.begin();
    return found->second->second;
}

void LRUCache::execute(const std::string& cmd, const std::vector<std::string>& tokens) {
    if (cmd == "SET") {
        if (tokens.size() != 2) throw std::runtime_error("Usage: SET <key> <value>");
        set(std::stoll(tokens[0]), std::stoll(tokens[1]));
        std::cout << "OK\n";
    } else if (cmd == "GET") {
        if (tokens.size() != 1) throw std::runtime_error("Usage: GET <key>");
        std::cout << get(std::stoll(tokens[0])) << '\n';
    } else {
        throw std::runtime_error("Unknown LRU cache command");
    }
}

void LRUCache::print() const {
    std::cout << "LRU (MRU -> LRU): ";
    bool first = true;
    for (const auto& entry : entries_) {
        if (!first) std::cout << ", ";
        std::cout << entry.first << " -> " << entry.second;
        first = false;
    }
    if (first) std::cout << "empty";
    std::cout << "\nCapacity: " << capacity_ << '\n';
}

void LRUCache::save(std::ostream& out) const {
    out << "LRU " << capacity_ << ' ' << entries_.size();
    // Preserve recency order when the cache is loaded next time.
    for (const auto& entry : entries_) out << ' ' << entry.first << ' ' << entry.second;
    out << '\n';
}

void LRUCache::load(std::istream& in) {
    std::size_t capacity = 0;
    std::size_t count = 0;
    if (!(in >> capacity >> count) || capacity == 0 || count > capacity) {
        throw std::runtime_error("Invalid LRU cache data");
    }

    capacity_ = capacity;
    entries_.clear();
    index_.clear();

    for (std::size_t i = 0; i < count; ++i) {
        long long key = 0;
        long long value = 0;
        if (!(in >> key >> value)) throw std::runtime_error("Invalid LRU cache entry");
        if (index_.find(key) != index_.end()) throw std::runtime_error("Duplicate key in LRU cache data");
        entries_.emplace_back(key, value);
        auto it = entries_.end();
        --it;
        index_[key] = it;
    }
}
