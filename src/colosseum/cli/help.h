#pragma once

#include <string_view>

namespace colosseum::cli {

void print_usage(std::string_view usage, std::string_view about);
void print_title(std::string_view title);
void print_row(std::string_view left, std::string_view right);

} // namespace colosseum::cli
