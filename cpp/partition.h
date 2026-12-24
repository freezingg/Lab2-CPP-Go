#ifndef PARTITION_H
#define PARTITION_H

#include "set.h"
#include <memory>
#include <string>
#include <vector>

// Разбивает исходное множество на непересекающиеся множества
// с суммой элементов targetSum. Подмножества также представлены классом Set.
bool partitionSet(const Set& source,
                  const std::string& targetSumText,
                  std::vector<std::unique_ptr<Set>>& parts,
                  std::string& error);

#endif
