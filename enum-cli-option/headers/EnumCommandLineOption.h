#pragma once

#include <format>
#include <iostream>
#include <string>

#include "ForEachMacro.h"

#define PARSE_CASE(value) \
    if (str == #value) return Option::value;
#define TO_STRING_CASE(value) \
    case Option::value: return #value;

#define ENUM_COMMAND_LINE_OPTION(name, ...) \
namespace name { \
    enum class Option { __VA_ARGS__ }; \
    Option parse(const std::string& str) { \
        FOR_EACH(PARSE_CASE, __VA_ARGS__) \
        throw std::invalid_argument(std::format("Invalid {}: {}", #name, str)); \
    } \
    std::string toString(Option option) { \
        switch (option) { \
            FOR_EACH(TO_STRING_CASE, __VA_ARGS__) \
            default: throw std::invalid_argument(std::format("Unknown {} option", #name)); \
        } \
    } \
    std::istream& operator>>(std::istream& is, Option& option) { \
        std::string str; \
        is >> str; \
        try { \
            option = parse(str); \
        } catch (const std::invalid_argument& e) { \
            is.setstate(std::ios::failbit); \
        } \
        return is; \
    } \
}
