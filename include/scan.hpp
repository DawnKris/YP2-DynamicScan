#pragma once

#include "parse.hpp"
#include "types.hpp"

#include <expected>
#include <string_view>
#include <tuple>
#include <utility>

namespace stdx {

template <typename... Ts>
std::expected<details::scan_result<Ts...>, details::scan_error>
scan(std::string_view input, std::string_view format) {
    using namespace details;

    auto parts = parse_sources<Ts...>(input, format);
    if (!parts) {
        return std::unexpected(parts.error());
    }
    auto& [fmt_parts, in_parts] = *parts;

    if (fmt_parts.size() != sizeof...(Ts) || in_parts.size() != sizeof...(Ts)) {
        return std::unexpected(scan_error{"Placeholders count does not match number of destination types"});
    }

    details::scan_result<Ts...> result{};
    details::scan_error err{};
    bool ok = true;

    auto process_one = [&](auto I_c) {
        if (!ok)
            return;
        constexpr std::size_t I = decltype(I_c)::value;
        using T = std::tuple_element_t<I, std::tuple<Ts...>>;

        auto parsed = parse_value_with_format<T>(in_parts[I], fmt_parts[I]);
        if (!parsed) {
            err = parsed.error();
            ok  = false;
            return;
        }
        std::get<I>(result.data) = std::move(*parsed);
    };


    [&]<std::size_t... Is>(std::index_sequence<Is...>) {
        (process_one(std::integral_constant<std::size_t, Is>{}), ...);
    }(std::make_index_sequence<sizeof...(Ts)>{});

    if (!ok)
        return std::unexpected(err);
    return result;
}

} // namespace stdx
