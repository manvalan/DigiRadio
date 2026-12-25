// uses-cert: stamp-file GOLD A02D-B270-2506-20CC
/// @file
/// Builds the JSON bodies of the answers, member by member.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace api {

/// A flag to write, so that no method takes a bare boolean.
// uses-cert: stamp GOLD 4F6B-FD27-07B9-0335
struct JsonBool {
    /// Value of the flag.
    bool value;
};

/// How a number is printed, to match the legacy firmware.
enum class NumberStyle {
    /// As a C++ stream prints it: six significant digits.
    General,
    /// One decimal, always written.
    OneDecimal,
    /// Two decimals, always written.
    TwoDecimals,
    /// The fewest digits that read back as the same number.
    Exact
};

/// A number and how to print it.
// uses-cert: stamp GOLD 1024-92FF-1981-089F
struct FormattedNumber {
    /// The number; infinity and NaN are written as null.
    double value;
    /// How it is printed.
    NumberStyle style;
};

class JsonArrayBuilder;

/// Builds an object whose members are written in the order they are added.
/// The names are written as given: the caller keeps them different.
// uses-cert: stamp GOLD EC8D-BC71-7449-4159
class JsonBuilder {
public:
    /// Adds a text, quoted and escaped.
    void addText(std::string_view name, std::string_view text);

    /// Adds a signed whole number.
    void addSigned(std::string_view name, std::int64_t number);

    /// Adds an unsigned whole number.
    void addUnsigned(std::string_view name, std::uint64_t number);

    /// Adds a number with at most two decimals, never with an exponent;
    /// infinity and NaN, which JSON lacks, are written as null.
    void addDecimal(std::string_view name, double number);

    /// Like addDecimal, with at most three decimals.
    void addFineDecimal(std::string_view name, double number);

    /// Adds a number printed in a style of the legacy firmware.
    void addNumber(std::string_view name, FormattedNumber number);

    /// Adds true or false.
    void addBool(std::string_view name, JsonBool flag);

    /// Adds a member whose value is null.
    void addNull(std::string_view name);

    /// Adds a nested object.
    void addObject(std::string_view name, const JsonBuilder &object);

    /// Adds a list.
    void addArray(std::string_view name, const JsonArrayBuilder &list);

    /// The object as JSON text, with every member added so far.
    [[nodiscard]] std::string str() const;

private:
    /// Adds a member whose value is already written as JSON.
    void addMember(std::string_view name, std::string_view valueText);

    std::string members_;
};

/// Builds a list whose elements are written in the order they are added.
// uses-cert: stamp GOLD C900-7BC2-116C-9A1F
class JsonArrayBuilder {
public:
    /// Adds an object.
    void addObject(const JsonBuilder &object);

    /// Adds a list as an element.
    void addArray(const JsonArrayBuilder &list);

    /// Adds true or false.
    void addBool(JsonBool flag);

    /// Adds a null element.
    void addNull();

    /// Adds a text, quoted and escaped.
    void addText(std::string_view text);

    /// Adds a signed whole number.
    void addSigned(std::int64_t number);

    /// Adds a number printed in a style of the legacy firmware.
    void addNumber(FormattedNumber number);

    /// The list as JSON text, with every element added so far.
    [[nodiscard]] std::string str() const;

private:
    std::string elements_;
};

}  // namespace api
