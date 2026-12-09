#include <string>
#include "colosseum/cli/command.h"
#include "colosseum/cli/help.h"
#include "colosseum/util/error.h"

namespace colosseum::cli::commands {

namespace {

int run(Args args) {
    if (!args.empty()) throw InputError("unexpected argument '" + std::string(args[0]) + "'");
    throw Error("logging out is not implemented yet");
}

void help() {
    print_usage("colosseum logout", "Delete the chess.com API token.");
}

} // namespace

const Command logout_command{"logout", "delete the saved chess.com API token", run, help};

} // namespace colosseum::cli::commands
