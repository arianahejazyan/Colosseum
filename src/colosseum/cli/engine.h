#pragma once

#include "colosseum/cli/option.h"
#include "colosseum/engine/config.h"

namespace colosseum::cli {

// Applies key=value tokens such as "name=A cmd=./a option.Hash=64" to an engine.
void parse_engine(Args tokens, engine::Config& engine);

} // namespace colosseum::cli
