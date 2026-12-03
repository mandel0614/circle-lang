#include "program.hpp"

#include <algorithm>
#include <cmath>
#include <locale>
#include <sstream>
#include <stdexcept>

namespace circle {

std::optional<double> parse_decimal(const std::string& text) {
    std::istringstream stream(text);
    stream.imbue(std::locale::classic());
    double value;
    if (text.find_first_not_of("0123456789.eE+-") != std::string::npos ||
        !(stream >> std::noskipws >> value) || !stream.eof() || !std::isfinite(value)) {
        return std::nullopt;
    }
    return value;
}

namespace {
void validate_values(const std::vector<double>& values, std::size_t count, const std::string& kind) {
    if (values.size() != count) {
        throw std::invalid_argument(kind + " count does not match the model");
    }
    if (!std::all_of(values.begin(), values.end(), [](double v) { return std::isfinite(v); })) {
        throw std::invalid_argument(kind + " values must be finite");
    }
}
}  // namespace

StepResult step(const Program& program, const std::vector<double>& inputs,
                const std::vector<double>& previous_state) {
    validate_values(inputs, program.inputs.size(), "input");
    validate_values(previous_state, program.states.size(), "state");
    StepResult result;
    result.state.reserve(program.states.size());
    for (std::size_t index = 0; index < program.states.size(); ++index) {
        const auto& state = program.states[index];
        const double previous = previous_state[index];
        const double target = inputs.at(state.target);
        double next = previous;
        if (state.fraction == 1.0) {
            next = target;
        } else if (state.fraction != 0.0) {
            next = (1.0 - state.fraction) * previous + state.fraction * target;
        }
        if (!std::isfinite(next)) {
            throw std::runtime_error("result out of range for state '" + state.name + "'");
        }
        result.state.push_back(next);
    }

    const auto signal = [&](std::size_t index) {
        return index < inputs.size() ? inputs[index] : result.state.at(index - inputs.size());
    };
    result.outputs.reserve(program.outputs.size());
    for (const auto& output : program.outputs) {
        double value = signal(output.left);
        if (output.right) {
            value -= signal(*output.right);
        }
        if (!std::isfinite(value)) {
            throw std::runtime_error("result out of range for output '" + output.name + "'");
        }
        result.outputs.push_back(value);
    }
    return result;
}

std::vector<double> evaluate(const Program& program, const std::vector<double>& inputs) {
    return step(program, inputs, std::vector<double>(program.states.size(), 0.0)).outputs;
}

}  // namespace circle
