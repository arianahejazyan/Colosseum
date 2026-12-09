#include "colosseum/cli/help.h"
#include <iostream>
#include <string>

namespace colosseum::cli {

void print_usage(std::string_view usage, std::string_view about) {
    std::cout << "usage: " << usage << "\n\n" << about << '\n';
}

void print_title(std::string_view title) {
    std::cout << '\n' << title << ":\n";
}

void print_row(std::string_view left, std::string_view right) {
    constexpr std::size_t indent = 4;
    constexpr std::size_t width  = 26;

    std::cout << std::string(indent, ' ') << left;
    if (left.size() + 2 > width) std::cout << '\n' << std::string(indent + width, ' ');
    else                         std::cout << std::string(width - left.size(), ' ');
    std::cout << right << '\n';
}

} // namespace colosseum::cli
