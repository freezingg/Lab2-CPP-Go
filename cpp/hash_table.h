#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

class RouteHashTable {
public:
    enum class Method { Linear, Double };

    struct Route {
        std::string from;
        std::string to;
        long long delay = 0;
    };

    struct PathResult {
        bool reachable = false;
        long long delay = 0;
        std::vector<std::string> path;
    };

    explicit RouteHashTable(Method method = Method::Linear, std::size_t capacity = 101);

    static Method parseMethod(const std::string& text);
    static std::string methodName(Method method);

    // Добавляет новый маршрут. Если пара серверов уже существует, возвращает false.
    bool add(const std::string& from, const std::string& to, long long delay);
    // Обновляет задержку существующего маршрута.
    bool update(const std::string& from, const std::string& to, long long delay);
    // Добавляет маршрут или обновляет его задержку.
    void addOrUpdate(const std::string& from, const std::string& to, long long delay);
    bool remove(const std::string& from, const std::string& to);
    std::optional<long long> find(const std::string& from, const std::string& to) const;

    std::vector<Route> routes() const;
    std::size_t size() const { return size_; }
    std::size_t capacity() const { return slots_.size(); }
    std::uint64_t probeCount() const { return probeCount_; }
    std::uint64_t operationCount() const { return operationCount_; }
    double averageProbes() const;
    Method method() const { return method_; }

    PathResult shortestPath(const std::string& start, const std::string& finish) const;

private:
    enum class State : unsigned char { Empty, Occupied, Deleted };
    struct Slot {
        State state = State::Empty;
        Route route;
        std::string key;
    };

    Method method_;
    std::vector<Slot> slots_;
    std::size_t size_ = 0;
    mutable std::uint64_t probeCount_ = 0;
    mutable std::uint64_t operationCount_ = 0;

    static std::string makeKey(const std::string& from, const std::string& to);
    static std::uint64_t primaryHash(const std::string& key);
    static std::uint64_t secondaryHash(const std::string& key);
    std::size_t probeIndex(const std::string& key, std::size_t attempt) const;
    std::optional<std::size_t> findIndex(const std::string& key) const;
    std::size_t insertionIndex(const std::string& key, bool& alreadyExists);
    void rehash(std::size_t newCapacity);
    static std::size_t nextPrime(std::size_t value);
};

#endif
