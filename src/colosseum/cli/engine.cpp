#include "colosseum/cli/engine.h"
#include <algorithm>

namespace colosseum::cli {

namespace {

void set_uci_option(std::string_view key, std::string_view value, engine::Config& engine) {
    const std::string name(key.substr(std::string_view("option.").size()));
    const auto it = std::ranges::find(engine.options, name, &std::pair<std::string, std::string>::first);
    if (it != engine.options.end()) it->second = value;
    else engine.options.emplace_back(name, value);
}

constexpr Key<engine::Config> keys[] = {
    {"name", [](auto, auto value, auto& e) { e.name = value; }},
    {"cmd", [](auto, auto value, auto& e) { e.cmd = value; }},
    {"dir", [](auto, auto value, auto& e) { e.dir = value; }},
    {"args", [](auto, auto value, auto& e) { e.args = value; }},
    {"option.", set_uci_option},
};

} // namespace

void parse_engine(Args tokens, engine::Config& engine) {
    parse_keys(tokens, keys, engine);
}

} // namespace colosseum::cli
