#include <cstdlib>
#include <iostream>
#include <string>
#include "colosseum/auth/token_store.h"
#include "colosseum/cli/command.h"
#include "colosseum/cli/help.h"
#include "colosseum/util/error.h"

namespace colosseum::cli::commands {

namespace {

int run(Args args) {
    if (!args.empty()) throw InputError("unexpected argument '" + std::string(args[0]) + "'");

    if (auth::delete_token()) std::cout << "Deleted " << auth::token_path().string() << ".\n";
    else                      std::cout << "No token was saved.\n";

    if (const char* value = std::getenv(auth::token_variable); value && *value) {
        std::cerr << "warning: " << auth::token_variable
                  << " is still set in your environment, so a token is still in use\n";
    }
    return 0;
}

void help() {
    print_usage("colosseum logout", "Delete the saved chess.com API token.");
}

} // namespace

const Command logout_command{"logout", "delete the saved chess.com API token", run, help};

} // namespace colosseum::cli::commands
