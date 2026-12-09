#pragma once

#include <span>
#include <string_view>
#include "colosseum/cli/option.h"

namespace colosseum::cli {

struct Command {
    std::string_view name;
    std::string_view summary;
    int  (*run)(Args args);
    void (*help)();
};

int dispatch(Args args, std::span<const Command> commands, void (*overview)());

void print_commands(std::string_view program, std::span<const Command> commands);

namespace commands {

extern const Command play_command;
extern const Command login_command;
extern const Command logout_command;

} // namespace commands

} // namespace colosseum::cli
