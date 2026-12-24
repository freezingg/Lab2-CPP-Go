#include "partition.h"

#include <algorithm>
#include <climits>
#include <functional>
#include <numeric>
#include <sstream>
#include <unordered_set>

namespace {
bool parseNatural(const std::string& text, long long& value) {
    if (text.empty()) return false;
    long long parsed = 0;
    for (unsigned char ch : text) {
        if (ch < '0' || ch > '9') return false;
        const int digit = ch - '0';
        if (parsed > (LLONG_MAX - digit) / 10) return false;
        parsed = parsed * 10 + digit;
    }
    if (parsed <= 0) return false;
    value = parsed;
    return true;
}
}

bool partitionSet(const Set& source,
                  const std::string& targetSumText,
                  std::vector<std::unique_ptr<Set>>& parts,
                  std::string& error) {
    parts.clear();

    long long target = 0;
    if (!parseNatural(targetSumText, target)) {
        error = "Target sum must be a positive natural number";
        return false;
    }

    const std::vector<std::string> rawValues = source.values();
    if (rawValues.empty()) {
        error = "The source set is empty";
        return false;
    }

    std::vector<long long> values;
    values.reserve(rawValues.size());
    std::unordered_set<long long> uniqueValues;
    long long total = 0;

    for (const std::string& raw : rawValues) {
        long long value = 0;
        if (!parseNatural(raw, value)) {
            error = "The set must contain only positive integers";
            return false;
        }
        if (!uniqueValues.insert(value).second) {
            error = "The set contains duplicate numeric values";
            return false;
        }
        if (total > LLONG_MAX - value) {
            error = "The sum of set elements is too large";
            return false;
        }
        total += value;
        values.push_back(value);
    }

    if (total % target != 0) {
        error = "The total sum is not divisible by the target sum";
        return false;
    }

    const long long partCountValue = total / target;
    if (partCountValue <= 0 || static_cast<unsigned long long>(partCountValue) > values.size()) {
        error = "The set cannot be divided into non-empty subsets with this sum";
        return false;
    }

    for (long long value : values) {
        if (value > target) {
            error = "An element is greater than the target subset sum";
            return false;
        }
    }

    std::sort(values.begin(), values.end(), std::greater<long long>());
    const std::size_t partCount = static_cast<std::size_t>(partCountValue);
    std::vector<long long> sums(partCount, 0);
    std::vector<std::vector<long long>> chosen(partCount);

    std::function<bool(std::size_t)> search = [&](std::size_t index) -> bool {
        if (index == values.size()) return true;

        const long long value = values[index];
        std::unordered_set<long long> triedSums;
        for (std::size_t i = 0; i < partCount; ++i) {
            if (sums[i] + value > target) continue;
            if (!triedSums.insert(sums[i]).second) continue;

            const bool wasEmpty = (sums[i] == 0);
            sums[i] += value;
            chosen[i].push_back(value);

            if (search(index + 1)) return true;

            chosen[i].pop_back();
            sums[i] -= value;

            // Пустые подмножества равнозначны: нет смысла пробовать остальные.
            if (wasEmpty) break;
        }
        return false;
    };

    if (!search(0)) {
        error = "The set cannot be partitioned into subsets with the requested sum";
        return false;
    }

    parts.reserve(partCount);
    for (std::size_t i = 0; i < partCount; ++i) {
        auto part = std::make_unique<Set>("subset" + std::to_string(i + 1));
        for (long long value : chosen[i]) part->add(std::to_string(value));
        parts.push_back(std::move(part));
    }
    return true;
}
