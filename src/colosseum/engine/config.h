#pragma once

#include <string>
#include <utility>
#include <vector>

namespace colosseum::engine {

struct Config {
    std::string name;
    std::string cmd;
    std::string dir;
    std::string args;
    std::vector<std::pair<std::string, std::string>> options;
};

} // namespace colosseum::engine
