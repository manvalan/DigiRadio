// uses-cert: stamp-file GOLD 06A7-93D4-EECE-37F0
/// @file
/// Member-by-member construction of a flat JSON object.

#include "boot/json_writer.hpp"

#include <string>

#include "boot/json_constants.hpp"

namespace boot {

namespace {

/// Appends a control character as its unicode escape.
// uses-cert: stamp GOLD 9E83-41F1-6E67-0DCB
void appendControl(std::string& out, unsigned char code) noexcept
{
    out += kJsonUnicodePrefix;
    out += kJsonHexDigits[code >> kJsonNibbleBits];
    out += kJsonHexDigits[code & kJsonNibbleMask];
}

/// Appends one character, escaped when a JSON string cannot hold it as is.
// uses-cert: stamp GOLD A16D-6056-B0F0-8C69
void appendEscaped(std::string& out, char symbol) noexcept
{
    const auto code = static_cast<unsigned char>(symbol);
    if (code < kJsonFirstPlain) {
        appendControl(out, code);
        return;
    }
    if (symbol == '"' || symbol == '\\') {
        out += '\\';
    }
    out += symbol;
}

}  // namespace

// uses-cert: stamp GOLD CA20-BF17-6EA5-61D3
void JsonObjectBuilder::addText(std::string_view name, std::string_view text)
{
    addMember(name, quoteJsonText(text));
}

// uses-cert: stamp GOLD B1CC-13AA-3BF0-5B97
void JsonObjectBuilder::addNumber(std::string_view name, std::uint64_t value)
{
    addMember(name, std::to_string(value));
}

// uses-cert: stamp GOLD 32A0-5CF5-1E01-E7FE
void JsonObjectBuilder::addLiteral(std::string_view name,
                                   std::string_view literal)
{
    addMember(name, literal);
}

// uses-cert: stamp GOLD 8B75-52F2-F5D1-8599
std::string JsonObjectBuilder::str() const
{
    return kJsonObjectOpen + members_ + kJsonObjectClose;
}

// uses-cert: stamp GOLD 73DE-00C7-A464-8AEE
std::size_t JsonObjectBuilder::size() const
{
    return members_.size() + sizeof(kJsonObjectOpen) - 1 +
           sizeof(kJsonObjectClose) - 1;
}

// uses-cert: stamp GOLD E476-B142-FA18-6F59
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

// uses-cert: stamp GOLD 1F5C-D1EE-7396-C4BF
std::string quoteJsonText(std::string_view text)
{
    std::string quoted = kJsonQuote;
    for (const char symbol : text) {
        appendEscaped(quoted, symbol);
    }
    return quoted + kJsonQuote;
}

}  // namespace boot
