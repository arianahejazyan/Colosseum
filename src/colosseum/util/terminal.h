#pragma once

#include <cstddef>
#include <string_view>
#include "colosseum/util/secret.h"

namespace colosseum {

// Reads one line from standard input, without the line ending. When standard
// input is a terminal, prints the prompt to standard error and hides what is
// typed; otherwise (a pipe or a file) reads silently. Throws InputError when
// the line is longer than max_size; the rest of the line is still consumed, so
// none of it is left behind for the shell to read.
Secret read_secret_line(std::string_view prompt, std::size_t max_size);

} // namespace colosseum
