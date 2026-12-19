#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include "colosseum/util/secret.h"

namespace colosseum::auth {

// The chess.com API token is kept in a file only the user can read:
//   Linux, BSD: $XDG_CONFIG_HOME/colosseum/token, by default ~/.config/colosseum/token
//   macOS:      ~/Library/Application Support/colosseum/token
//   Windows:    %LOCALAPPDATA%\colosseum\token
// The COLOSSEUM_TOKEN environment variable, when set, takes precedence over the file.

inline constexpr std::size_t max_token_size = 2048;
inline constexpr const char* token_variable = "COLOSSEUM_TOKEN";

std::filesystem::path token_path();

// Trims surrounding whitespace and line endings, then checks the token is
// printable ASCII without spaces. Throws InputError, without echoing the token.
void clean_token(Secret& token);

// Writes the token atomically, replacing any saved before. Throws Error on failure.
void save_token(const Secret& token);

// Returns the token from COLOSSEUM_TOKEN, or else from the file, or nothing
// when neither is set. Refuses a file that other users could read.
std::optional<Secret> load_token();

// Deletes the token file. Returns false when there was none. Throws Error on failure.
bool delete_token();

} // namespace colosseum::auth
