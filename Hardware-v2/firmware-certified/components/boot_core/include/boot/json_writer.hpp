// uses-cert: stamp-file GOLD B995-1427-7122-BE57
/// @file
/// Builds one flat JSON object member by member.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace boot {

/// Builds a JSON object whose members are added in order. Text values are
/// quoted and escaped; numbers and literals are written as they are.
// uses-cert: stamp GOLD 85FE-A837-658C-F7FD
class JsonObjectBuilder {
public:
    /// Adds a member whose value is a text.
    void addText(std::string_view name, std::string_view text);

    /// Adds a member whose value is an unsigned number.
    void addNumber(std::string_view name, std::uint64_t value);

    /// Adds a member whose value is a JSON literal such as true.
    void addLiteral(std::string_view name, std::string_view literal);

    /// The object as JSON text, with every member added so far.
    [[nodiscard]] std::string str() const;

    /// Length of the text str() would give now, without building it.
    [[nodiscard]] std::size_t size() const;

private:
    /// Appends one member whose value is already written as JSON.
    void addMember(std::string_view name, std::string_view valueText);

    std::string members_;
};

/// Quotes a text as a JSON string, escaping the quote, the backslash and
/// the control characters.
[[nodiscard]] std::string quoteJsonText(std::string_view text);

}  // namespace boot
