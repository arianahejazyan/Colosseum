#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "colosseum/util/error.h"

namespace colosseum::cli {

using Args = std::span<const std::string_view>;

struct Arity {
    std::size_t min;
    std::size_t max;
};

inline constexpr Arity flag{0, 0};
inline constexpr Arity one{1, 1};
inline constexpr Arity many{1, SIZE_MAX};

template <class T>
struct Option {
    std::string_view name;
    std::string_view syntax;
    Arity arity;
    void (*apply)(Args values, T& target);
};

// One entry of a key=value list, such as the keys after --engine.
// A name ending in '.' matches any key with that prefix, e.g. "option." matches "option.Hash".
template <class T>
struct Key {
    std::string_view name;
    void (*apply)(std::string_view key, std::string_view value, T& target);
};

bool        is_option(std::string_view token);
void        check_arity(std::string_view name, Arity arity, std::string_view syntax, std::size_t count);
std::string did_you_mean(std::string_view word, std::span<const std::string_view> candidates);
bool        key_matches(std::string_view name, std::string_view key);

std::pair<std::string_view, std::string_view> split_key_value(std::string_view token);

template <class T, std::size_t N>
void parse(Args args, const Option<T> (&options)[N], T& target) {
    for (std::size_t i = 0; i < args.size();) {
        std::string_view name = args[i++];
        std::vector<std::string_view> values;
        if (const auto eq = name.find('='); name.starts_with("--") && eq != std::string_view::npos) {
            values.push_back(name.substr(eq + 1));
            name = name.substr(0, eq);
        }

        const auto* option = std::ranges::find(options, name, &Option<T>::name);

        if (option == std::end(options)) {
            std::vector<std::string_view> names;
            for (const auto& o : options) names.push_back(o.name);
            throw InputError("unknown option '" + std::string(name) + "'" + did_you_mean(name, names));
        }

        while (i < args.size() && !is_option(args[i])) values.push_back(args[i++]);

        check_arity(name, option->arity, option->syntax, values.size());
        option->apply(values, target);
    }
}

template <class T, std::size_t N>
void parse_keys(Args tokens, const Key<T> (&keys)[N], T& target) {
    for (const auto token : tokens) {
        const auto [key, value] = split_key_value(token);
        const auto* entry = std::ranges::find_if(keys, [&](const Key<T>& k) { return key_matches(k.name, key); });

        if (entry == std::end(keys)) {
            std::vector<std::string_view> names;
            for (const auto& k : keys) names.push_back(k.name);
            throw InputError("unknown key '" + std::string(key) + "'" + did_you_mean(key, names));
        }
        entry->apply(key, value, target);
    }
}

} // namespace colosseum::cli
