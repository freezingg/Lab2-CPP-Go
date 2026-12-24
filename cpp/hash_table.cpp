#include "hash_table.h"

#include <algorithm>
#include <cctype>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <unordered_map>

RouteHashTable::RouteHashTable(Method method, std::size_t capacity)
    : method_(method), slots_(nextPrime(std::max<std::size_t>(capacity, 11))) {}

RouteHashTable::Method RouteHashTable::parseMethod(const std::string& text) {
    std::string normalized = text;
    std::transform(normalized.begin(), normalized.end(), normalized.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
    if (normalized == "LINEAR" || normalized == "L") return Method::Linear;
    if (normalized == "DOUBLE" || normalized == "DOUBLE_HASHING" || normalized == "D") {
        return Method::Double;
    }
    throw std::invalid_argument("Hash method must be LINEAR or DOUBLE");
}

std::string RouteHashTable::methodName(Method method) {
    return method == Method::Linear ? "LINEAR" : "DOUBLE";
}

std::string RouteHashTable::makeKey(const std::string& from, const std::string& to) {
    // Длина первого имени исключает неоднозначность составного ключа.
    return std::to_string(from.size()) + ":" + from + to;
}

std::uint64_t RouteHashTable::primaryHash(const std::string& key) {
    return static_cast<std::uint64_t>(std::hash<std::string>{}(key));
}

std::uint64_t RouteHashTable::secondaryHash(const std::string& key) {
    // FNV-1a: отдельная хеш-функция для шага двойного хеширования.
    std::uint64_t hash = 14695981039346656037ULL;
    for (unsigned char ch : key) {
        hash ^= ch;
        hash *= 1099511628211ULL;
    }
    return hash;
}

std::size_t RouteHashTable::probeIndex(const std::string& key, std::size_t attempt) const {
    const std::size_t cap = slots_.size();
    const std::size_t first = static_cast<std::size_t>(primaryHash(key) % cap);
    if (method_ == Method::Linear) return (first + attempt) % cap;

    const std::size_t step = 1 + static_cast<std::size_t>(secondaryHash(key) % (cap - 1));
    return (first + (attempt * step) % cap) % cap;
}

std::optional<std::size_t> RouteHashTable::findIndex(const std::string& key) const {
    for (std::size_t attempt = 0; attempt < slots_.size(); ++attempt) {
        const std::size_t index = probeIndex(key, attempt);
        ++probeCount_;
        const Slot& slot = slots_[index];
        if (slot.state == State::Empty) return std::nullopt;
        if (slot.state == State::Occupied && slot.key == key) return index;
    }
    return std::nullopt;
}

std::size_t RouteHashTable::insertionIndex(const std::string& key, bool& alreadyExists) {
    std::optional<std::size_t> firstDeleted;
    for (std::size_t attempt = 0; attempt < slots_.size(); ++attempt) {
        const std::size_t index = probeIndex(key, attempt);
        ++probeCount_;
        Slot& slot = slots_[index];
        if (slot.state == State::Occupied && slot.key == key) {
            alreadyExists = true;
            return index;
        }
        if (slot.state == State::Deleted && !firstDeleted) firstDeleted = index;
        if (slot.state == State::Empty) {
            alreadyExists = false;
            return firstDeleted.value_or(index);
        }
    }
    if (firstDeleted) {
        alreadyExists = false;
        return *firstDeleted;
    }
    throw std::runtime_error("Hash table is full");
}

std::size_t RouteHashTable::nextPrime(std::size_t value) {
    auto isPrime = [](std::size_t n) {
        if (n < 2) return false;
        for (std::size_t d = 2; d <= n / d; ++d) {
            if (n % d == 0) return false;
        }
        return true;
    };
    while (!isPrime(value)) ++value;
    return value;
}

void RouteHashTable::rehash(std::size_t newCapacity) {
    std::vector<Slot> old = std::move(slots_);
    slots_.assign(nextPrime(newCapacity), Slot{});
    size_ = 0;
    for (const Slot& slot : old) {
        if (slot.state == State::Occupied) add(slot.route.from, slot.route.to, slot.route.delay);
    }
}

bool RouteHashTable::add(const std::string& from, const std::string& to, long long delay) {
    if (delay < 0) throw std::invalid_argument("Route delay cannot be negative");
    if ((size_ + 1) * 10 >= slots_.size() * 7) rehash(slots_.size() * 2 + 1);

    const std::string key = makeKey(from, to);
    bool exists = false;
    const std::size_t index = insertionIndex(key, exists);
    ++operationCount_;
    if (exists) return false;

    Slot& slot = slots_[index];
    slot.state = State::Occupied;
    slot.key = key;
    slot.route = Route{from, to, delay};
    ++size_;
    return true;
}

bool RouteHashTable::update(const std::string& from, const std::string& to, long long delay) {
    if (delay < 0) throw std::invalid_argument("Route delay cannot be negative");
    const auto index = findIndex(makeKey(from, to));
    ++operationCount_;
    if (!index) return false;
    slots_[*index].route.delay = delay;
    return true;
}

void RouteHashTable::addOrUpdate(const std::string& from, const std::string& to, long long delay) {
    if (!update(from, to, delay)) add(from, to, delay);
}

bool RouteHashTable::remove(const std::string& from, const std::string& to) {
    const auto index = findIndex(makeKey(from, to));
    ++operationCount_;
    if (!index) return false;
    slots_[*index].state = State::Deleted;
    slots_[*index].key.clear();
    --size_;
    return true;
}

std::optional<long long> RouteHashTable::find(const std::string& from, const std::string& to) const {
    const auto index = findIndex(makeKey(from, to));
    ++operationCount_;
    if (!index) return std::nullopt;
    return slots_[*index].route.delay;
}

std::vector<RouteHashTable::Route> RouteHashTable::routes() const {
    std::vector<Route> result;
    result.reserve(size_);
    for (const Slot& slot : slots_) {
        if (slot.state == State::Occupied) result.push_back(slot.route);
    }
    return result;
}

double RouteHashTable::averageProbes() const {
    return operationCount_ == 0 ? 0.0 : static_cast<double>(probeCount_) / operationCount_;
}

RouteHashTable::PathResult RouteHashTable::shortestPath(const std::string& start,
                                                         const std::string& finish) const {
    PathResult result;
    if (start.empty() || finish.empty()) return result;
    if (start == finish) {
        result.reachable = true;
        result.delay = 0;
        result.path.push_back(start);
        return result;
    }

    std::unordered_map<std::string, std::vector<std::pair<std::string, long long>>> graph;
    for (const Route& route : routes()) graph[route.from].push_back({route.to, route.delay});

    using QueueItem = std::pair<long long, std::string>;
    std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<QueueItem>> queue;
    std::unordered_map<std::string, long long> distance;
    std::unordered_map<std::string, std::string> previous;
    distance[start] = 0;
    queue.push({0, start});

    while (!queue.empty()) {
        const auto [currentDistance, current] = queue.top();
        queue.pop();
        const auto known = distance.find(current);
        if (known == distance.end() || currentDistance != known->second) continue;
        if (current == finish) break;

        const auto adjacent = graph.find(current);
        if (adjacent == graph.end()) continue;
        for (const auto& edge : adjacent->second) {
            const std::string& next = edge.first;
            const long long weight = edge.second;
            if (currentDistance > std::numeric_limits<long long>::max() - weight) continue;
            const long long candidate = currentDistance + weight;
            const auto old = distance.find(next);
            if (old == distance.end() || candidate < old->second) {
                distance[next] = candidate;
                previous[next] = current;
                queue.push({candidate, next});
            }
        }
    }

    const auto finalDistance = distance.find(finish);
    if (finalDistance == distance.end()) return result;

    result.reachable = true;
    result.delay = finalDistance->second;
    for (std::string vertex = finish;; vertex = previous.at(vertex)) {
        result.path.push_back(vertex);
        if (vertex == start) break;
    }
    std::reverse(result.path.begin(), result.path.end());
    return result;
}
