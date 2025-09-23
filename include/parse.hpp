#pragma once

#include <expected>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <charconv>
#include <type_traits>

#include "types.hpp"

namespace stdx::details {

template <class T>
concept allowed_type =
    std::is_integral_v<T> ||
    std::is_floating_point_v<T> ||
    std::is_convertible_v<T, std::string_view>;

enum class conv_kind { any, d, u, f, s };

inline std::expected<conv_kind, scan_error>
parse_spec(std::string_view fmt) {
    if (fmt.empty()) 
        return conv_kind::any;
    if (fmt.size() == 2 && fmt[0] == '%') {
        switch (fmt[1]) {
            case 'd':
                return conv_kind::d;
            case 'u':
                return conv_kind::u;
            case 'f':
                return conv_kind::f;
            case 's':
                return conv_kind::s;
            default:
                break;
        }
    }
    return std::unexpected(scan_error{"Unsupported format specifier (allowed: {}, {%d}, {%u}, {%f}, {%s})"});
}

template <class Num>
static constexpr bool parse_numeric(std::string_view sv, Num &out) {
    auto *b = sv.data();
    auto *e = b + sv.size();
    auto [ptr, ec] = std::from_chars(b, e, out);
    return ec == std::errc{} && ptr == e;
}

template <allowed_type T>
static inline std::expected<T, scan_error>
parse_value(std::string_view input)
{
    if constexpr (std::is_integral_v<T>) {
        T value{};
        if constexpr (std::is_unsigned_v<T>) {
            if (!input.empty() && input.front() == '-') {
                return std::unexpected(scan_error{"Failed to parse unsigned integer"});
            }
        }
        if (!parse_numeric(input, value)) {
            return std::unexpected(scan_error{"Failed to parse integer type"});
        }
        return value;

    } else if constexpr (std::is_floating_point_v<T>) {
        T value{};
        if (!parse_numeric(input, value)) {
            return std::unexpected(scan_error{"Failed to parse floating number"});
        }
        return value;

    } else if constexpr (std::is_same_v<T, std::string>) {
        return std::string(input);

    } else if constexpr (std::is_constructible_v<T, std::string_view>) {
        return T(input);

    } else {
        static_assert(!std::is_same_v<T, T>, "Type is not allowed");
        return std::unexpected(scan_error{"Type is not allowed"});
    }
}

template <allowed_type T>
static inline std::expected<T, scan_error>
parse_value_with_format(std::string_view input, std::string_view fmt)
{
    auto kind = parse_spec(fmt);
    if (!kind.has_value()) {
        return std::unexpected(kind.error());
    }

    switch (*kind) {
        case conv_kind::any: {
            return parse_value<T>(input);
        }
        case conv_kind::d: {
            if constexpr (std::is_integral_v<T> && !std::is_unsigned_v<T>) {
                return parse_value<T>(input);
            } else {
                return std::unexpected(scan_error{"Format specifier does not match signed integer type"});
            }
        }
        case conv_kind::u: {
            if constexpr (std::is_integral_v<T> && std::is_unsigned_v<T>) {
                return parse_value<T>(input);
            } else {
                return std::unexpected(scan_error{"Format specifier does not match unsigned integer type"});
            }
        }
        case conv_kind::f: {
            if constexpr (std::is_floating_point_v<T>) {
                return parse_value<T>(input);
            } else {
                return std::unexpected(scan_error{"Format specifier does not match floating type"});
            }
        }
        case conv_kind::s: {
            if constexpr (std::is_convertible_v<T, std::string_view>) {
                return parse_value<T>(input);
            } else {
                return std::unexpected(scan_error{"Format specifier does not match string type"});
            }
        }
    }

    return std::unexpected(scan_error{"Type is not allowed"});
}

// Функция для проверки корректности входных данных и выделения из обеих строк интересующих данных для парсинга
template <typename... Ts>
std::expected<std::pair<std::vector<std::string_view>, std::vector<std::string_view>>, scan_error>
parse_sources(std::string_view input, std::string_view format) {
    std::vector<std::string_view> format_parts;  // Части формата между {}
    std::vector<std::string_view> input_parts;
    size_t start = 0;
    while (true) {
        size_t open = format.find('{', start);
        if (open == std::string_view::npos) {
            break;
        }
        size_t close = format.find('}', open);
        if (close == std::string_view::npos) {
            break;
        }

        // Если между предыдущей } и текущей { есть текст,
        // проверяем его наличие во входной строке
        if (open > start) {
            std::string_view between = format.substr(start, open - start);
            auto pos = input.find(between);
            if (input.size() < between.size() || pos == std::string_view::npos) {
                return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
            }
            if (start != 0) {
                input_parts.emplace_back(input.substr(0, pos));
            }

            input = input.substr(pos + between.size());
        }

        // Сохраняем спецификатор формата (то, что между {})
        format_parts.push_back(format.substr(open + 1, close - open - 1));
        start = close + 1;
    }

    // Проверяем оставшийся текст после последней }
    if (start < format.size()) {
        std::string_view remaining_format = format.substr(start);
        auto pos = input.find(remaining_format);
        if (input.size() < remaining_format.size() || pos == std::string_view::npos) {
            return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
        }
        input_parts.emplace_back(input.substr(0, pos));
        input = input.substr(pos + remaining_format.size());
    } else {
        input_parts.emplace_back(input);
    }
    return std::pair{format_parts, input_parts};
}

} // namespace stdx::details