#pragma once

#include <cstddef>
#include <iosfwd>
#include <optional>
#include <string>
#include <vector>

namespace circle {

// Operands refer to input slots in declaration order.
struct Output {
    std::string name;
    std::size_t left;
    std::optional<std::size_t> right;
};

struct Program {
    std::vector<std::string> inputs;
    std::vector<Output> outputs;
};

Program parse(std::istream& source);
std::vector<double> evaluate(const Program& program, const std::vector<double>& inputs);

}  // namespace circle
