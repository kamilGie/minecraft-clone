#pragma once
#include "spdlog/fmt/ostr.h"
#include <glm/glm.hpp>
#include <magic_enum.h>

template <typename T>
struct fmt::formatter<T, std::enable_if_t<std::is_enum_v<T>, char>>
    : formatter<std::string_view> {
    static constexpr auto parse(format_parse_context& ctx) { return ctx.begin(); }

    auto format(T e, format_context& ctx) const {
        return formatter<std::string_view>::format(magic_enum::enum_name(e), ctx);
    }
};

template<>
struct fmt::formatter<glm::vec2> {
    static constexpr auto parse(format_parse_context &ctx) { return ctx.begin(); }

    static auto format(const glm::vec2 &v, format_context &ctx) {
        return fmt::format_to(ctx.out(), "({:.2f}, {:.2f})", v.x, v.y);
    }
};

template<>
struct fmt::formatter<glm::vec3> {
    static constexpr auto parse(format_parse_context &ctx) { return ctx.begin(); }

    static auto format(const glm::vec3 &v, format_context &ctx) {
        return fmt::format_to(ctx.out(), "({:.2f}, {:.2f}, {:.2f})", v.x, v.y, v.z);
    }
};

template<>
struct fmt::formatter<glm::vec4> {
    static constexpr auto parse(format_parse_context &ctx) { return ctx.begin(); }

    static auto format(const glm::vec4 &v, format_context &ctx) {
        return fmt::format_to(ctx.out(), "({:.2f}, {:.2f}, {:.2f}, {:.2f})", v.x, v.y, v.z, v.w);
    }
};
