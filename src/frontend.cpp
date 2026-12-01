#include "program.hpp"

#include <istream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace circle {
namespace {

[[noreturn]] void fail(std::size_t line, const std::string& message) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + message);
}

bool starts_identifier(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

std::vector<std::string> tokenize(const std::string& line, std::size_t number) {
    std::vector<std::string> tokens;
    std::size_t pos = 0;
    while (pos < line.size()) {
        const char c = line[pos++];
        if (c == '#') break;
        if (c == ' ' || c == '\t' || c == '\r') continue;
        if (c == '=' || c == '-') {
            tokens.emplace_back(1, c);
            continue;
        }
        if (!starts_identifier(c)) {
            fail(number, "unexpected character at column " + std::to_string(pos));
        }
        const auto start = pos - 1;
        while (pos < line.size() &&
               (starts_identifier(line[pos]) || (line[pos] >= '0' && line[pos] <= '9'))) {
            ++pos;
        }
        tokens.push_back(line.substr(start, pos - start));
    }
    return tokens;
}

void require_identifier(const std::string& token, std::size_t line) {
    if (!starts_identifier(token.front()) || token == "input" || token == "output") {
        fail(line, "expected an identifier, found '" + token + "'");
    }
}

bool read_line(std::istream& source, std::string& line, std::size_t number) {
    line.clear();
    try {
        std::getline(source, line);
    } catch (...) {
        // A stream can throw on ordinary EOF or rethrow its buffer's read error.
        if (source.bad() || !source.eof()) fail(number, "could not read source");
    }
    if (source.bad() || (source.fail() && !source.eof())) {
        fail(number, "could not read source");
    }
    return !source.eof() || !line.empty();
}

}  // namespace

Program parse(std::istream& source) {
    Program program;
    // Inputs carry indices; outputs reserve a name but cannot be operands.
    std::unordered_map<std::string, std::optional<std::size_t>> declarations;
    std::size_t number = 1;
    std::string line;
    for (; read_line(source, line, number); ++number) {
        const auto tokens = tokenize(line, number);
        if (tokens.empty()) continue;
        const bool is_input = tokens.front() == "input";
        if (is_input) {
            if (!program.outputs.empty()) fail(number, "input declarations must precede outputs");
            if (tokens.size() != 2) fail(number, "expected 'input NAME'");
        } else if (tokens.front() == "output") {
            if ((tokens.size() != 4 && tokens.size() != 6) || tokens[2] != "=" ||
                (tokens.size() == 6 && tokens[4] != "-")) {
                fail(number, "expected 'output NAME = INPUT' or 'output NAME = INPUT - INPUT'");
            }
        } else {
            fail(number, "expected 'input' or 'output', found '" + tokens.front() + "'");
        }

        const auto& name = tokens[1];
        require_identifier(name, number);
        if (declarations.count(name)) fail(number, "duplicate declaration '" + name + "'");
        if (is_input) {
            declarations.emplace(name, program.inputs.size());
            program.inputs.push_back(name);
            continue;
        }
        auto input_index = [&](const std::string& operand) {
            require_identifier(operand, number);
            const auto it = declarations.find(operand);
            if (it == declarations.end() || !it->second) {
                fail(number, "expected a declared input, found '" + operand + "'");
            }
            return *it->second;
        };
        Output output{name, input_index(tokens[3]), std::nullopt};
        if (tokens.size() == 6) output.right = input_index(tokens[5]);
        program.outputs.push_back(output);
        declarations.emplace(name, std::nullopt);
    }
    if (program.outputs.empty()) fail(number, "expected at least one output");
    return program;
}

}  // namespace circle
