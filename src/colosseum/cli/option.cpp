#include "colosseum/cli/option.h"
#include <charconv>
#include <numeric>

namespace colosseum::cli {

namespace {

bool is_number(std::string_view s) {
    double value;
    const auto [end, ec] = std::from_chars(s.data(), s.data() + s.size(), value);
    return ec == std::errc{} && end == s.data() + s.size();
}

std::size_t edit_distance(std::string_view a, std::string_view b) {
    std::vector<std::size_t> row(b.size() + 1);
    std::iota(row.begin(), row.end(), 0);
    for (std::size_t i = 1; i <= a.size(); ++i) {
        std::size_t diagonal = std::exchange(row[0], i);
        for (std::size_t j = 1; j <= b.size(); ++j) {
            const std::size_t above = row[j];
            row[j] = std::min({row[j] + 1, row[j - 1] + 1, diagonal + (a[i - 1] != b[j - 1])});
            diagonal = above;
        }
    }
    return row.back();
}

} // namespace

bool is_option(std::string_view token) {
    return token.size() > 1 && token[0] == '-' && !is_number(token);
}

void check_arity(std::string_view name, Arity arity, std::string_view syntax, std::size_t count) {
    if (count >= arity.min && count <= arity.max) return;
    const std::string option = "option \"" + std::string(name) + "\" ";
    if (arity.max == 0) throw InputError(option + "expects no values");
    if (arity.max == 1) throw InputError(option + "expects exactly one value");
    if (syntax.contains('=')) throw InputError(option + "expects key=value parameters");
    throw InputError(option + "expects at least one value");
}

std::pair<std::string_view, std::string_view> split_key_value(std::string_view token) {
    const auto pos = token.find('=');
    if (pos == std::string_view::npos || pos == 0) {
        throw InputError("expected key=value, got '" + std::string(token) + "'");
    }
    return {token.substr(0, pos), token.substr(pos + 1)};
}

bool key_matches(std::string_view name, std::string_view key) {
    if (name.ends_with('.')) return key.starts_with(name) && key.size() > name.size();
    return key == name;
}

std::string did_you_mean(std::string_view word, std::span<const std::string_view> candidates) {
    std::string_view best;
    std::size_t best_distance = 3;
    for (const auto candidate : candidates) {
        if (const auto d = edit_distance(word, candidate); d > 0 && d < best_distance) {
            best = candidate;
            best_distance = d;
        }
    }
    return best.empty() ? "" : " (did you mean '" + std::string(best) + "'?)";
}

} // namespace colosseum::cli
