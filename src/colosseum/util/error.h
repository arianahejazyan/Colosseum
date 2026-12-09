#pragma once

#include <stdexcept>

namespace colosseum {

struct Error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct InputError : Error {
    using Error::Error;
};

} // namespace colosseum
