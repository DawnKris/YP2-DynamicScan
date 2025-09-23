#pragma once

#include <string>
#include <tuple>
#include <utility>

namespace stdx::details {

// Класс для хранения ошибки неуспешного сканирования

struct scan_error {
    std::string message;
};

// Шаблонный класс для хранения результатов успешного сканирования

template <typename... Ts>
struct scan_result {
    using tuple_type = std::tuple<Ts...>;

    tuple_type data{};

    constexpr tuple_type& values() & noexcept { return data; }
    constexpr const tuple_type& values() const& noexcept { return data; }
    constexpr tuple_type&& values() && noexcept { return std::move(data); }
};

} // namespace stdx::details
