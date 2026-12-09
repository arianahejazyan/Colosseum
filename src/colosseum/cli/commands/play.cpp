#include "colosseum/cli/command.h"
#include "colosseum/cli/help.h"
#include "colosseum/cli/engine.h"
#include "colosseum/play/config.h"

namespace colosseum::cli::commands {

namespace {

constexpr Option<play::Config> options[] = {
    {"--engine", "<key>=<value>...", many,
        [](auto v, auto& c) { parse_engine(v, c.engine); }},
};

int run(Args args) {
    play::Config config;
    parse(args, options, config);
    throw Error("playing on chess.com is not implemented yet");
}

void help() {
    print_usage("colosseum play [<options>]", "Play on chess.com with an engine.");
}

} // namespace

const Command play_command{"play", "play on chess.com with an engine", run, help};

} // namespace colosseum::cli::commands
