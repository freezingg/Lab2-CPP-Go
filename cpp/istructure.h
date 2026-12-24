#ifndef ISTRUCTURE_H
#define ISTRUCTURE_H

#include <iosfwd>
#include <string>
#include <vector>

class IStructure {
public:
    virtual ~IStructure() = default;
    virtual void execute(const std::string& cmd, const std::vector<std::string>& tokens) = 0;
    virtual void print() const = 0;
    virtual void save(std::ostream& out) const = 0;
    virtual void load(std::istream& in) = 0;
    virtual char getType() const = 0;
};

#endif
