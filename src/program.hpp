#pragma once

#include <cstddef>
#include <iosfwd>
#include <optional>
#include <string>
#include <vector>

namespace circle {

struct State {
    std::string name;
    std::size_t target;  // Index in the input array.
    double fraction;
};

// Signal indices address the inputs followed by the updated states.
struct Output {
    std::string name;
    std::size_t left;
    std::optional<std::size_t> right;
};

struct Program {
    std::vector<std::string> inputs;
    std::vector<State> states;
    std::vector<Output> outputs;
};

struct StepResult {
    std::vector<double> outputs;
    std::vector<double> state;
};

std::optional<double> parse_decimal(const std::string& text);
Program parse(std::istream& source);
void emit_python(std::ostream& out, const Program& program);
StepResult step(const Program& program, const std::vector<double>& inputs,
                const std::vector<double>& previous_state);
// Evaluate one tick from the model's initial state.
std::vector<double> evaluate(const Program& program, const std::vector<double>& inputs);

}  // namespace circle
