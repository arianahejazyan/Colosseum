#include "colosseum/cli/cli.h"
#include <exception>
#include <iostream>
#include <vector>
#include "colosseum/cli/command.h"

#ifndef COLOSSEUM_VERSION
#define COLOSSEUM_VERSION "unknown"
#endif

namespace colosseum::cli {

namespace {

constexpr std::string_view version = "colosseum " COLOSSEUM_VERSION;

constexpr int bug_exit_code = 70;

int report_bug(std::string_view what) {
    std::cerr << "error: internal error: " << what << "\n\n"
                 "This is a bug in colosseum, not a problem with your command.\n"
                 "Please report it at https://github.com/arianahejazyan/Colosseum/issues/new and include:\n"
                 "  - the command you ran (remove secrets such as API tokens)\n"
                 "  - the full output above\n"
                 "  - your operating system and the version: " << version << '\n';
    return bug_exit_code;
}

const Command all_commands[] = {
    commands::play_command,
    commands::login_command,
    commands::logout_command,
};

void overview() {
    print_commands("colosseum", all_commands);
}

} // namespace

int run(int argc, char const* argv[]) {
    const std::vector<std::string_view> args(argv + 1, argv + argc);
    if (args.size() == 1 && args[0] == "--version") {
        std::cout << version << '\n';
        return 0;
    }

    try {
        return dispatch(args, all_commands, overview);
    } catch (const std::exception& e) {
        return report_bug(e.what());
    } catch (...) {
        return report_bug("unknown exception");
    }
}

} // namespace colosseum::cli
