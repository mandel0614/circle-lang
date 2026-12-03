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

bool is_digit(char c) {
    return c >= '0' && c <= '9';
}

std::vector<std::string> tokenize(const std::string& line, std::size_t number) {
    std::vector<std::string> tokens;
    std::size_t pos = 0;
    while (pos < line.size()) {
        const char c = line[pos++];
        if (c == '#') break;
        if (c == ' ' || c == '\t' || c == '\r') continue;
        const auto start = pos - 1;
        if (starts_identifier(c)) {
            while (pos < line.size() && (starts_identifier(line[pos]) || is_digit(line[pos]))) {
                ++pos;
            }
        } else if (is_digit(c) || c == '.' || c == '+' ||
                   (c == '-' && pos < line.size() && (is_digit(line[pos]) || line[pos] == '.'))) {
            const auto end = line.find_first_not_of("0123456789.eE+-", pos);
            pos = end == std::string::npos ? line.size() : end;
        } else if (c != '=' && c != '-') {
            fail(number, "unexpected character at column " + std::to_string(pos));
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
    // Input and state names address signal slots. Outputs only reserve a name.
    std::unordered_map<std::string, std::optional<std::size_t>> declarations;
    std::size_t number = 1;
    std::string line;
    for (; read_line(source, line, number); ++number) {
        const auto tokens = tokenize(line, number);
        if (tokens.empty()) continue;
        const auto& kind = tokens.front();
        if (kind != "input" && kind != "state" && kind != "output") {
            fail(number, "expected 'input', 'state' or 'output', found '" + kind + "'");
        }
        if (tokens.size() < 2) fail(number, "expected a name after '" + kind + "'");
        const auto& name = tokens[1];
        require_identifier(name, number);
        if (declarations.count(name)) fail(number, "duplicate declaration '" + name + "'");
        if (kind == "input") {
            if (!program.states.empty() || !program.outputs.empty()) {
                fail(number, "input declarations must precede states and outputs");
            }
            if (tokens.size() != 2) fail(number, "expected 'input NAME'");
            declarations.emplace(name, program.inputs.size());
            program.inputs.push_back(name);
            continue;
        }
        auto signal_index = [&](const std::string& operand) {
            require_identifier(operand, number);
            const auto it = declarations.find(operand);
            if (it == declarations.end() || !it->second) {
                fail(number, "expected a declared input or state, found '" + operand + "'");
            }
            return *it->second;
        };
        if (kind == "state") {
            if (!program.outputs.empty()) fail(number, "state declarations must precede outputs");
            if (tokens.size() != 6 || tokens[2] != "tracks" || tokens[4] != "by") {
                fail(number, "expected 'state NAME tracks INPUT by FRACTION'");
            }
            const auto target = signal_index(tokens[3]);
            if (target >= program.inputs.size()) {
                fail(number, "state must track a declared input, found '" + tokens[3] + "'");
            }
            const auto fraction = parse_decimal(tokens[5]);
            if (!fraction || *fraction < 0 || *fraction > 1) {
                fail(number, "expected a finite fraction from 0 to 1, found '" + tokens[5] + "'");
            }
            declarations.emplace(name, program.inputs.size() + program.states.size());
            program.states.push_back({name, target, *fraction});
            continue;
        }
        if ((tokens.size() != 4 && tokens.size() != 6) || tokens[2] != "=" ||
            (tokens.size() == 6 && tokens[4] != "-")) {
            fail(number, "expected 'output NAME = SIGNAL' or 'output NAME = SIGNAL - SIGNAL'");
        }
        Output output{name, signal_index(tokens[3]), std::nullopt};
        if (tokens.size() == 6) output.right = signal_index(tokens[5]);
        program.outputs.push_back(output);
        declarations.emplace(name, std::nullopt);
    }
    if (program.outputs.empty()) fail(number, "expected at least one output");
    return program;
}

}  // namespace circle
