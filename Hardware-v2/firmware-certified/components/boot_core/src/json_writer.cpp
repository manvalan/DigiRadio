// uses-cert: stamp-file GOLD 4240-3D20-BBCA-D37F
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

// uses-cert: stamp GOLD 2E95-3CC2-2662-07FD
void JsonObjectBuilder::addText(std::string_view name, std::string_view text)
{
    addMember(name, quoteJsonText(text));
}

// uses-cert: stamp GOLD C467-BD44-4A30-5DE8
void JsonObjectBuilder::addNumber(std::string_view name, std::uint64_t value)
{
    addMember(name, std::to_string(value));
}

// uses-cert: stamp GOLD 30AF-8D60-078F-E064
void JsonObjectBuilder::addLiteral(std::string_view name,
                                   std::string_view literal)
{
    addMember(name, literal);
}

// uses-cert: stamp GOLD 7531-C635-52A5-866D
std::string JsonObjectBuilder::str() const
{
    return kJsonObjectOpen + members_ + kJsonObjectClose;
}

// uses-cert: stamp GOLD E7B8-CF39-8069-CF96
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
