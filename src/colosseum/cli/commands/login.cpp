#include <iostream>
#include <string>
#include "colosseum/auth/token_store.h"
#include "colosseum/cli/command.h"
#include "colosseum/cli/help.h"
#include "colosseum/util/error.h"
#include "colosseum/util/terminal.h"

namespace colosseum::cli::commands {

namespace {

int run(Args args) {
    // The token is never accepted as an argument: arguments show up in shell
    // history and in process listings other users can read.
    if (!args.empty()) {
        throw InputError("unexpected argument '" + std::string(args[0]) +
                         "'; give the token on standard input instead (see 'colosseum login --help')");
    }

    Secret token = read_secret_line("chess.com API token (input is hidden): ", auth::max_token_size);
    auth::clean_token(token);
    auth::save_token(token);
    std::cout << "Saved the token in " << auth::token_path().string() << ".\n";
    return 0;
}

void help() {
    print_usage("colosseum login",
                "Save a chess.com API token in a file only you can read.\n"
                "\n"
                "The token is read from standard input: type or paste it at the prompt,\n"
                "where it is hidden, or pipe it in, as in 'colosseum login < token.txt'.\n"
                "Running login again replaces the saved token.\n"
                "\n"
                "The COLOSSEUM_TOKEN environment variable, when set, is used instead of\n"
                "the saved token.");
}

} // namespace

const Command login_command{"login", "save a chess.com API token", run, help};

} // namespace colosseum::cli::commands
