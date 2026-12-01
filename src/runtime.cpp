#include "program.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace circle {

std::vector<double> evaluate(const Program& program, const std::vector<double>& inputs) {
    if (inputs.size() != program.inputs.size()) {
        throw std::invalid_argument("input count does not match program");
    }
    if (!std::all_of(inputs.begin(), inputs.end(), [](double value) { return std::isfinite(value); })) {
        throw std::invalid_argument("inputs must be finite");
    }

    std::vector<double> values;
    values.reserve(program.outputs.size());
    for (const auto& output : program.outputs) {
        double value = inputs.at(output.left);
        if (output.right) {
            value -= inputs.at(*output.right);
        }
        if (!std::isfinite(value)) {
            throw std::runtime_error("result out of range for output '" + output.name + "'");
        }
        values.push_back(value);
    }
    return values;
}

}  // namespace circle
