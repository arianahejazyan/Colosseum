#include "colosseum/cli/command.h"
#include <algorithm>
#include <iostream>
#include <vector>
#include "colosseum/cli/help.h"
#include "colosseum/util/error.h"

namespace colosseum::cli {

namespace {

bool is_help(std::string_view arg) { return arg == "-h" || arg == "--help"; }

} // namespace

void print_commands(std::string_view program, std::span<const Command> commands) {
    std::cout << "usage: " << program << " <command> [<options>]\n";
    print_title("commands");
    for (const auto& command : commands) print_row(command.name, command.summary);
}

int dispatch(Args args, std::span<const Command> commands, void (*overview)()) {
    if (args.empty()) {
        overview();
        return 2;
    }

    const bool help = args[0] == "help" || is_help(args[0]);
    if (help) args = args.subspan(1);
    if (args.empty()) {
        overview();
        return 0;
    }

    const std::string_view name = args[0];
    const auto command = std::ranges::find(commands, name, &Command::name);
    if (command == commands.end()) {
        std::vector<std::string_view> names;
        for (const auto& c : commands) names.push_back(c.name);
        std::cerr << "error: unknown command '" << name << "'" << did_you_mean(name, names) << '\n';
        return 2;
    }

    const Args rest = args.subspan(1);
    if (help || std::ranges::any_of(rest, is_help)) {
        command->help();
        return 0;
    }

    try {
        return command->run(rest);
    } catch (const InputError& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 2;
    } catch (const Error& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
}

} // namespace colosseum::cli
