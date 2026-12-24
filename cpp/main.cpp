#include "set.h"
#include "stack.h"
#include "partition.h"
#include "array.h"
#include "tree.h"
#include "hash_table.h"
#include "lru_cache.h"

#include <cctype>
#include <climits>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
std::vector<std::string> splitWords(const std::string& text) {
    std::istringstream input(text);
    std::vector<std::string> words;
    std::string word;
    while (input >> std::quoted(word)) words.push_back(word);
    return words;
}

using RouteTables = std::map<std::string, std::unique_ptr<RouteHashTable>>;

RouteHashTable& getRouteTable(RouteTables& tables, RouteHashTable::Method method) {
    const std::string key = RouteHashTable::methodName(method);
    auto it = tables.find(key);
    if (it == tables.end()) {
        it = tables.emplace(key, std::make_unique<RouteHashTable>(method)).first;
    }
    return *it->second;
}

long long parseDelay(const std::string& text) {
    std::size_t parsed = 0;
    long long value = 0;
    try {
        value = std::stoll(text, &parsed);
    } catch (const std::exception&) {
        throw std::runtime_error("Delay must be a non-negative integer");
    }
    if (parsed != text.size() || value < 0) {
        throw std::runtime_error("Delay must be a non-negative integer");
    }
    return value;
}

void loadData(const std::string& fileName,
              std::map<std::string, std::unique_ptr<Set>>& sets,
              std::map<std::string, std::unique_ptr<Array>>& arrays,
              RouteTables& routeTables,
              std::unique_ptr<LRUCache>& lruCache) {
    std::ifstream in(fileName);
    if (!in) return;
    std::string type;
    while (in >> type) {
        if (type == "SET") {
            auto item = std::make_unique<Set>();
            item->load(in);
            sets[item->name()] = std::move(item);
        } else if (type == "ARRAY") {
            auto item = std::make_unique<Array>();
            item->load(in);
            arrays[item->name()] = std::move(item);
        } else if (type == "LRU") {
            auto item = std::make_unique<LRUCache>(1);
            item->load(in);
            lruCache = std::move(item);
        } else if (type == "ROUTE") {
            std::string methodText;
            std::string from;
            std::string to;
            long long delay = 0;
            if (!(in >> methodText >> std::quoted(from) >> std::quoted(to) >> delay)) {
                throw std::runtime_error("Invalid route data in file");
            }
            const auto method = RouteHashTable::parseMethod(methodText);
            getRouteTable(routeTables, method).addOrUpdate(from, to, delay);
        } else {
            std::string rest;
            std::getline(in, rest);
        }
    }
}

void saveData(const std::string& fileName,
              const std::map<std::string, std::unique_ptr<Set>>& sets,
              const std::map<std::string, std::unique_ptr<Array>>& arrays,
              const RouteTables& routeTables,
              const std::unique_ptr<LRUCache>& lruCache) {
    std::ofstream out(fileName, std::ios::trunc);
    if (!out) throw std::runtime_error("Cannot save file");
    for (const auto& entry : sets) entry.second->save(out);
    for (const auto& entry : arrays) entry.second->save(out);
    if (lruCache) lruCache->save(out);
    for (const auto& tableEntry : routeTables) {
        for (const auto& route : tableEntry.second->routes()) {
            out << "ROUTE " << tableEntry.first << ' '
                << std::quoted(route.from) << ' ' << std::quoted(route.to) << ' '
                << route.delay << '\n';
        }
    }
}

void printSubarrays(const Array& array) {
    const auto subsets = array.allSubarrays();
    std::cout << '[';
    for (std::size_t i = 0; i < subsets.size(); ++i) {
        if (i != 0) std::cout << ", ";
        std::cout << '{';
        for (std::size_t j = 0; j < subsets[i].size(); ++j) {
            if (j != 0) std::cout << ", ";
            std::cout << subsets[i][j];
        }
        std::cout << '}';
    }
    std::cout << "]\n";
}

void printHelp() {
    std::cout << "Commands:\n"
              << "  EXPR <expression>       Evaluate +, -, *, parentheses\n"
              << "  SETADD <name> <value>   Add an element to a set\n"
              << "  SETDEL <name> <value>   Remove an element from a set\n"
              << "  SET_AT <name> <value>   Check whether an element exists\n"
              << "  PRINT <name>            Print a set\n"
              << "  SETPART <name> <sum>    Partition a natural-number set\n"
              << "  ARRADD <name> <value>   Append a value to an array\n"
              << "  ARRDEL <name> <index>   Delete an array element by index\n"
              << "  ARRPRINT <name>         Print an array\n"
              << "  ARRSUB <name>           Print all distinct subsets\n"
              << "  TREEBRANCH <numbers> 0  Print BST vertices with two children\n"
              << "  ROUTEADD <method> <from> <to> <delay>  Add a route\n"
              << "  ROUTEUPDATE <method> <from> <to> <delay>  Update route delay\n"
              << "  ROUTESET <method> <from> <to> <delay>  Add or update a route\n"
              << "  ROUTEDEL <method> <from> <to>  Delete a route\n"
              << "  ROUTE <method> <start> <finish>  Find minimum-delay path\n"
              << "  HASHBENCH <count>       Compare linear and double hashing\n"
              << "  LRUINIT <capacity>      Create/reset an LRU cache\n"
              << "  SET <key> <value>       Insert/update a cache entry\n"
              << "  GET <key>               Get a value and mark key as recently used\n"
              << "  LRUPRINT                Show cache from most to least recently used\n"
              << "  HELP                    Show this help\n";
}
}

int main(int argc, char* argv[]) {
    std::string fileName;
    std::string query;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--file" && i + 1 < argc) fileName = argv[++i];
        else if (arg == "--query" && i + 1 < argc) query = argv[++i];
        else {
            std::cerr << "Usage: ./laba2 --file <path> --query \"<command>\"\n";
            return 1;
        }
    }
    if (fileName.empty() || query.empty()) {
        std::cerr << "Usage: ./laba2 --file <path> --query \"<command>\"\n";
        return 1;
    }

    std::ifstream check(fileName);
    if (!check) std::cout << "Error: File not found\n";
    check.close();

    try {
        std::map<std::string, std::unique_ptr<Set>> sets;
        std::map<std::string, std::unique_ptr<Array>> arrays;
        RouteTables routeTables;
        std::unique_ptr<LRUCache> lruCache;
        loadData(fileName, sets, arrays, routeTables, lruCache);

        std::size_t firstSpace = query.find_first_of(" \t\r\n");
        std::string command = firstSpace == std::string::npos ? query : query.substr(0, firstSpace);
        std::string rest = firstSpace == std::string::npos ? "" : query.substr(firstSpace + 1);
        while (!rest.empty() && std::isspace(static_cast<unsigned char>(rest.front()))) rest.erase(rest.begin());

        if (command == "HELP") {
            printHelp();
        } else if (command == "EXPR") {
            if (rest.empty()) throw std::runtime_error("Expression is empty");
            std::cout << evaluateExpression(rest) << '\n';
        } else if (command == "SETADD" || command == "SETDEL" || command == "SET_AT") {
            auto args = splitWords(rest);
            if (args.size() != 2) throw std::runtime_error("Usage: " + command + " <name> <value>");
            auto it = sets.find(args[0]);
            if (command == "SETADD") {
                if (it == sets.end()) it = sets.emplace(args[0], std::make_unique<Set>(args[0])).first;
                it->second->execute(command, {args[1]});
            } else if (it == sets.end()) {
                std::cout << "FALSE\n";
            } else {
                it->second->execute(command, {args[1]});
            }
        } else if (command == "SETPART") {
            auto args = splitWords(rest);
            if (args.size() != 2) throw std::runtime_error("Usage: SETPART <name> <target_sum>");
            auto it = sets.find(args[0]);
            if (it == sets.end()) {
                std::cout << "ERROR: Set not found\n";
            } else {
                std::vector<std::unique_ptr<Set>> parts;
                std::string error;
                if (!partitionSet(*it->second, args[1], parts, error)) {
                    std::cout << "ERROR: " << error << '\n';
                } else {
                    for (std::size_t i = 0; i < parts.size(); ++i) {
                        std::cout << "Subset " << (i + 1) << " (sum = " << args[1] << "): {";
                        const auto values = parts[i]->values();
                        for (std::size_t j = 0; j < values.size(); ++j) {
                            if (j != 0) std::cout << ", ";
                            std::cout << values[j];
                        }
                        std::cout << "}\n";
                    }
                }
            }
        } else if (command == "PRINT") {
            auto args = splitWords(rest);
            if (args.size() != 1) throw std::runtime_error("Usage: PRINT <name>");
            auto it = sets.find(args[0]);
            if (it == sets.end()) std::cout << "ERROR\n";
            else it->second->print();
        } else if (command == "ARRADD" || command == "ARRDEL") {
            auto args = splitWords(rest);
            if (args.size() != 2) throw std::runtime_error("Usage: " + command + " <name> <value_or_index>");
            auto it = arrays.find(args[0]);
            if (command == "ARRADD" && it == arrays.end()) {
                it = arrays.emplace(args[0], std::make_unique<Array>(args[0])).first;
            }
            if (it == arrays.end()) {
                std::cout << "ERROR: Array not found\n";
            } else {
                it->second->execute(command, {args[1]});
            }
        } else if (command == "ARRPRINT" || command == "ARRSUB") {
            auto args = splitWords(rest);
            if (args.size() != 1) throw std::runtime_error("Usage: " + command + " <name>");
            auto it = arrays.find(args[0]);
            if (it == arrays.end()) {
                std::cout << "ERROR: Array not found\n";
            } else if (command == "ARRPRINT") {
                it->second->print();
            } else {
                printSubarrays(*it->second);
            }
        } else if (command == "TREEBRANCH") {
            const auto args = splitWords(rest);
            if (args.empty() || args.back() != "0") {
                throw std::runtime_error("Sequence must end with 0");
            }

            BinarySearchTree tree;
            bool sentinelFound = false;
            for (std::size_t i = 0; i < args.size(); ++i) {
                std::size_t parsed = 0;
                long long value = 0;
                try {
                    value = std::stoll(args[i], &parsed);
                } catch (const std::exception&) {
                    throw std::runtime_error("Sequence must contain only integers");
                }
                if (parsed != args[i].size() || value < INT_MIN || value > INT_MAX) {
                    throw std::runtime_error("Sequence contains an invalid integer");
                }
                if (value == 0) {
                    if (i != args.size() - 1) {
                        throw std::runtime_error("Zero must be the last element of the sequence");
                    }
                    sentinelFound = true;
                    break;
                }
                tree.insert(static_cast<int>(value));
            }

            if (!sentinelFound) throw std::runtime_error("Sequence must end with 0");
            const auto branches = tree.verticesWithTwoChildren();
            if (branches.empty()) {
                std::cout << "No vertices with two children\n";
            } else {
                for (std::size_t i = 0; i < branches.size(); ++i) {
                    if (i != 0) std::cout << ' ';
                    std::cout << branches[i];
                }
                std::cout << '\n';
            }
        } else if (command == "ROUTEADD" || command == "ROUTEUPDATE" || command == "ROUTESET") {
            const auto args = splitWords(rest);
            if (args.size() != 4) {
                throw std::runtime_error("Usage: " + command + " <LINEAR|DOUBLE> <from> <to> <delay>");
            }
            const auto method = RouteHashTable::parseMethod(args[0]);
            const long long delay = parseDelay(args[3]);
            RouteHashTable& table = getRouteTable(routeTables, method);
            bool result = false;
            if (command == "ROUTEADD") result = table.add(args[1], args[2], delay);
            else if (command == "ROUTEUPDATE") result = table.update(args[1], args[2], delay);
            else {
                table.addOrUpdate(args[1], args[2], delay);
                result = true;
            }
            std::cout << (result ? "TRUE\n" : "FALSE\n");
        } else if (command == "ROUTEDEL") {
            const auto args = splitWords(rest);
            if (args.size() != 3) throw std::runtime_error("Usage: ROUTEDEL <LINEAR|DOUBLE> <from> <to>");
            const auto method = RouteHashTable::parseMethod(args[0]);
            auto it = routeTables.find(RouteHashTable::methodName(method));
            const bool result = it != routeTables.end() && it->second->remove(args[1], args[2]);
            std::cout << (result ? "TRUE\n" : "FALSE\n");
        } else if (command == "ROUTE") {
            const auto args = splitWords(rest);
            if (args.size() != 3) throw std::runtime_error("Usage: ROUTE <LINEAR|DOUBLE> <start> <finish>");
            const auto method = RouteHashTable::parseMethod(args[0]);
            auto it = routeTables.find(RouteHashTable::methodName(method));
            if (it == routeTables.end()) {
                std::cout << "ERROR: No routes are stored for this hash method\n";
            } else {
                const auto result = it->second->shortestPath(args[1], args[2]);
                if (!result.reachable) {
                    std::cout << "ERROR: Route does not exist\n";
                } else {
                    std::cout << "Minimal delay = " << result.delay << '\n';
                    std::cout << "Route: ";
                    for (std::size_t i = 0; i < result.path.size(); ++i) {
                        if (i != 0) std::cout << " -> ";
                        std::cout << result.path[i];
                    }
                    std::cout << '\n';
                }
            }
        } else if (command == "LRUINIT") {
            const auto args = splitWords(rest);
            if (args.size() != 1) throw std::runtime_error("Usage: LRUINIT <capacity>");
            std::size_t capacity = 0;
            try {
                std::size_t parsed = 0;
                capacity = std::stoull(args[0], &parsed);
                if (parsed != args[0].size() || capacity == 0 || capacity > 1000000) {
                    throw std::runtime_error("capacity must be between 1 and 1000000");
                }
            } catch (const std::exception&) {
                throw std::runtime_error("capacity must be between 1 and 1000000");
            }
            lruCache = std::make_unique<LRUCache>(capacity);
            std::cout << "LRU cache initialized (capacity=" << capacity << ")\n";
        } else if (command == "SET" || command == "GET") {
            if (!lruCache) throw std::runtime_error("LRU cache is not initialized. Use LRUINIT <capacity>");
            auto args = splitWords(rest);
            lruCache->execute(command, args);
        } else if (command == "LRUPRINT") {
            if (!rest.empty()) throw std::runtime_error("Usage: LRUPRINT");
            if (!lruCache) throw std::runtime_error("LRU cache is not initialized. Use LRUINIT <capacity>");
            lruCache->print();
        } else if (command == "HASHBENCH") {
            const auto args = splitWords(rest);
            if (args.size() != 1) throw std::runtime_error("Usage: HASHBENCH <count>");
            std::size_t count = 0;
            try {
                std::size_t parsed = 0;
                count = std::stoull(args[0], &parsed);
                if (parsed != args[0].size() || count == 0 || count > 1000000) {
                    throw std::runtime_error("count must be between 1 and 1000000");
                }
            } catch (const std::exception&) {
                throw std::runtime_error("count must be between 1 and 1000000");
            }

            for (const auto method : {RouteHashTable::Method::Linear, RouteHashTable::Method::Double}) {
                RouteHashTable benchmark(method);
                const auto started = std::chrono::steady_clock::now();
                for (std::size_t i = 0; i < count; ++i) {
                    benchmark.add("server" + std::to_string(i),
                                  "server" + std::to_string(i + 1),
                                  static_cast<long long>(i % 31 + 1));
                }
                const auto finished = std::chrono::steady_clock::now();
                const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(finished - started).count();
                std::cout << RouteHashTable::methodName(method)
                          << ": entries=" << benchmark.size()
                          << ", capacity=" << benchmark.capacity()
                          << ", average_probes=" << std::fixed << std::setprecision(3)
                          << benchmark.averageProbes()
                          << ", time_us=" << elapsed << '\n';
            }
        } else {
            throw std::runtime_error("Unknown command. Type HELP");
        }

        saveData(fileName, sets, arrays, routeTables, lruCache);
        std::cout << "Saved to " << fileName << '\n';
    } catch (const std::exception& e) {
        std::cout << "ERROR: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
