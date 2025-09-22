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

template <class T> struct is_allowed_type : std::false_type {};
template <> struct is_allowed_type<int8_t>   : std::true_type {};
template <> struct is_allowed_type<int16_t>  : std::true_type {};
template <> struct is_allowed_type<int32_t>  : std::true_type {};
template <> struct is_allowed_type<int64_t>  : std::true_type {};
template <> struct is_allowed_type<uint8_t>  : std::true_type {};
template <> struct is_allowed_type<uint16_t> : std::true_type {};
template <> struct is_allowed_type<uint32_t> : std::true_type {};
template <> struct is_allowed_type<uint64_t> : std::true_type {};
template <> struct is_allowed_type<float>    : std::true_type {};
template <> struct is_allowed_type<double>   : std::true_type {};
template <> struct is_allowed_type<std::string>      : std::true_type {};
template <> struct is_allowed_type<std::string_view> : std::true_type {};

template <class T>
inline constexpr bool is_allowed_type_v = is_allowed_type<std::remove_cv_t<T>>::value;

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

inline constexpr bool is_signed_integral(conv_kind k) {
    return k == conv_kind::d || k == conv_kind::any; 
}
inline constexpr bool is_unsigned_integral(conv_kind k) {
    return k == conv_kind::u || k == conv_kind::any; 
}
inline constexpr bool is_floating(conv_kind k) {
    return k == conv_kind::f || k == conv_kind::any; 
}
inline constexpr bool is_string(conv_kind k) {
    return k == conv_kind::s || k == conv_kind::any; 
}

template <typename T>
std::expected<T, scan_error> parse_value(std::string_view input) {
    static_assert(is_allowed_type_v<T>, "Type is not allowed by scan() requirements");

    using U = std::remove_cv_t<T>;

    if constexpr (std::is_same_v<U, std::string> || std::is_same_v<U, std::string_view>) {
        if constexpr (std::is_same_v<U, std::string>)
            return T{input};
        else
            return T{input};
    }

    if constexpr (std::is_integral_v<U> && std::is_signed_v<U>) {
        U value{};
        const char* first = input.data();
        const char* last  = input.data() + input.size();
        auto [ptr, ec] = std::from_chars(first, last, value, 10);
        if (ec != std::errc{} || ptr != last)
            return std::unexpected(scan_error{"Failed to parse signed integer"});
        return value;
    }

    if constexpr (std::is_integral_v<U> && std::is_unsigned_v<U>) {
        U value{};
        const char* first = input.data();
        const char* last  = input.data() + input.size();
        auto [ptr, ec] = std::from_chars(first, last, value, 10);
        if (ec != std::errc{} || ptr != last)
            return std::unexpected(scan_error{"Failed to parse unsigned integer"});
        return value;
    }

    if constexpr (std::is_floating_point_v<U>) {
        U value{};
        const char* first = input.data();
        const char* last  = input.data() + input.size();
        auto [ptr, ec] = std::from_chars(first, last, value);
        if (ec != std::errc{} || ptr != last)
            return std::unexpected(scan_error{"Failed to parse floating number"});
        return value;
    }

    return std::unexpected(scan_error{"Type is not allowed"});
}

// Функция для парсинга значения с учетом спецификатора формата
template <typename T>
std::expected<T, scan_error>
parse_value_with_format(std::string_view input, std::string_view fmt) {
    static_assert(is_allowed_type_v<T>, "Type is not allowed by scan() requirements");

    auto spec = parse_spec(fmt);
    if (!spec)
        return std::unexpected(spec.error());
    const conv_kind kind = *spec;

    if (kind == conv_kind::any) {
        return parse_value<T>(input);
    }

    using U = std::remove_cv_t<T>;

    if constexpr (std::is_same_v<U, std::string> || std::is_same_v<U, std::string_view>) {
        if (!is_string(kind))
            return std::unexpected(scan_error{"Format specifier does not match string type"});
        if constexpr (std::is_same_v<U, std::string>)
            return T{input};
        else
            return T{input};
    }

    if constexpr (std::is_integral_v<U> && std::is_signed_v<U>) {
        if (!is_signed_integral(kind))
            return std::unexpected(scan_error{"Format specifier does not match signed integer type"});
        U value{};
        const char* first = input.data();
        const char* last  = input.data() + input.size();
        auto [ptr, ec] = std::from_chars(first, last, value, 10);
        if (ec != std::errc{} || ptr != last)
            return std::unexpected(scan_error{"Failed to parse signed integer"});
        return value;
    }

    if constexpr (std::is_integral_v<U> && std::is_unsigned_v<U>) {
        if (!is_unsigned_integral(kind))
            return std::unexpected(scan_error{"Format specifier does not match unsigned integer type"});
        U value{};
        const char* first = input.data();
        const char* last  = input.data() + input.size();
        auto [ptr, ec] = std::from_chars(first, last, value, 10);
        if (ec != std::errc{} || ptr != last)
            return std::unexpected(scan_error{"Failed to parse unsigned integer"});
        return value;
    }

    if constexpr (std::is_floating_point_v<U>) {
        if (!is_floating(kind))
            return std::unexpected(scan_error{"Format specifier does not match floating type"});
        U value{};
        const char* first = input.data();
        const char* last  = input.data() + input.size();
        auto [ptr, ec] = std::from_chars(first, last, value);
        if (ec != std::errc{} || ptr != last)
            return std::unexpected(scan_error{"Failed to parse floating number"});
        return value;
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