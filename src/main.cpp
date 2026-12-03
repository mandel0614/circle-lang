#include "program.hpp"

#include <charconv>
#include <fstream>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

void usage(std::ostream& out) {
    out << "Usage: circle check FILE\n"
           "       circle compile FILE\n"
           "       circle run FILE [NAME=VALUE ...]\n"
           "       circle --help\n";
}

std::vector<double> read_inputs(const circle::Program& program, int count, char** arguments) {
    std::unordered_map<std::string, std::optional<double>> bindings;
    for (const auto& name : program.inputs) {
        bindings.emplace(name, std::nullopt);
    }

    for (int i = 0; i < count; ++i) {
        const std::string argument = arguments[i];
        const auto equals = argument.find('=');
        if (equals == std::string::npos || equals == 0) {
            throw std::runtime_error("expected NAME=VALUE, got '" + argument + "'");
        }
        const auto name = argument.substr(0, equals);
        const auto binding = bindings.find(name);
        if (binding == bindings.end()) {
            throw std::runtime_error("unknown input '" + name + "'");
        }
        if (binding->second.has_value()) {
            throw std::runtime_error("duplicate binding for input '" + name + "'");
        }
        const auto text = argument.substr(equals + 1);
        const auto value = circle::parse_decimal(text);
        if (!value) {
            throw std::runtime_error("expected a finite decimal number, got '" + text + "'");
        }
        binding->second = value;
    }

    std::vector<double> values;
    values.reserve(program.inputs.size());
    for (const auto& name : program.inputs) {
        const auto& value = bindings.at(name);
        if (!value.has_value()) {
            throw std::runtime_error("missing binding for input '" + name + "'");
        }
        values.push_back(*value);
    }
    return values;
}

void print_value(double value) {
    char buffer[64];
    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value,
                                      std::chars_format::general);
    if (result.ec != std::errc{}) {
        throw std::runtime_error("could not format numeric output");
    }
    std::cout.write(buffer, result.ptr - buffer);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--help") {
        usage(std::cout);
        return 0;
    }
    const std::string command = argc > 1 ? argv[1] : "";
    if (argc < 3 || (command != "check" && command != "compile" && command != "run") ||
        (command != "run" && argc != 3)) {
        usage(std::cerr);
        return 2;
    }

    const std::string filename = argv[2];
    try {
        std::ifstream source(filename);
        if (!source) {
            throw std::runtime_error("could not open source file");
        }
        source.exceptions(std::ios::badbit);
        const auto program = circle::parse(source);
        if (command == "compile") {
            circle::emit_python(std::cout, program);
        } else if (command == "run") {
            const auto values = read_inputs(program, argc - 3, argv + 3);
            const auto outputs = circle::evaluate(program, values);
            for (std::size_t i = 0; i < program.outputs.size(); ++i) {
                std::cout << program.outputs[i].name << '=';
                print_value(outputs.at(i));
                std::cout << '\n';
            }
        }
        if (!std::cout.flush()) {
            throw std::runtime_error("could not write output");
        }
    } catch (const std::exception& error) {
        std::cerr << "circle: " << filename << ": " << error.what() << '\n';
        return 1;
    }
    return 0;
}
