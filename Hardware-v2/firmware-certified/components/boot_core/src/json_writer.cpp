// uses-cert: stamp-file GOLD 36E8-58CC-5A27-6B3E
/// @file
/// Member-by-member construction of a flat JSON object.

#include "boot/json_writer.hpp"

#include <string>

#include "boot/json_constants.hpp"

namespace boot {

namespace {

/// Appends one character, escaped when it would end a JSON string early.
// uses-cert: stamp GOLD ACC9-F994-7BDA-CB03
void appendEscaped(std::string& out, char symbol) noexcept
{
    if (symbol == '"' || symbol == '\\') {
        out += '\\';
    }
    out += symbol;
}

}  // namespace

// uses-cert: stamp GOLD DC79-46E6-29B8-663D
void JsonObjectBuilder::addText(std::string_view name, std::string_view text)
{
    addMember(name, quoteJsonText(text));
}

// uses-cert: stamp GOLD C502-688A-7F2C-E229
void JsonObjectBuilder::addNumber(std::string_view name, std::uint32_t value)
{
    addMember(name, std::to_string(value));
}

// uses-cert: stamp GOLD 21C4-5FFB-53D4-15CE
void JsonObjectBuilder::addLiteral(std::string_view name,
                                   std::string_view literal)
{
    addMember(name, literal);
}

// uses-cert: stamp GOLD 9D66-5650-B992-BAD6
std::string JsonObjectBuilder::str() const
{
    return kJsonObjectOpen + members_ + kJsonObjectClose;
}

// uses-cert: stamp GOLD DC79-C972-EDDB-75D3
void JsonObjectBuilder::addMember(std::string_view name,
                                  std::string_view valueText)
{
    if (!members_.empty()) {
        members_ += kJsonFieldSeparator;
    }
    members_ += quoteJsonText(name);
    members_ += kJsonNameSeparator;
    members_ += valueText;
}

// uses-cert: stamp GOLD 771E-9A88-9220-C0C5
std::string quoteJsonText(std::string_view text)
{
    std::string quoted = kJsonQuote;
    for (const char symbol : text) {
        appendEscaped(quoted, symbol);
    }
    return quoted + kJsonQuote;
}

}  // namespace boot
