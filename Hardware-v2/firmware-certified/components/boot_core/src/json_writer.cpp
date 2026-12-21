// uses-cert: stamp-file GOLD 08B4-7869-A611-16D3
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

// uses-cert: stamp GOLD 6EF7-45C2-BC6A-7DC3
void JsonObjectBuilder::addText(std::string_view name, std::string_view text)
{
    addMember(name, quoteJsonText(text));
}

// uses-cert: stamp GOLD 1D01-A228-8C80-7BCC
void JsonObjectBuilder::addNumber(std::string_view name, std::uint32_t value)
{
    addMember(name, std::to_string(value));
}

// uses-cert: stamp GOLD FDA9-15AA-769B-5322
void JsonObjectBuilder::addLiteral(std::string_view name,
                                   std::string_view literal)
{
    addMember(name, literal);
}

// uses-cert: stamp GOLD 01B9-DEBA-89BD-25CE
std::string JsonObjectBuilder::str() const
{
    return kJsonObjectOpen + members_ + kJsonObjectClose;
}

// uses-cert: stamp GOLD F081-1331-38F5-E191
std::size_t JsonObjectBuilder::size() const
{
    return members_.size() + sizeof(kJsonObjectOpen) - 1 +
           sizeof(kJsonObjectClose) - 1;
}

// uses-cert: stamp GOLD C930-3C8F-6089-FB5A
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
