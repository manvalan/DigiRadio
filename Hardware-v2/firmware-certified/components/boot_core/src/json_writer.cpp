// uses-cert: stamp-file GOLD 5DED-5214-8F64-BDEE
/// @file
/// Member-by-member construction of a flat JSON object.

#include "boot/json_writer.hpp"

#include <string>

#include "boot/json_constants.hpp"

namespace boot {

namespace {

/// Appends a control character as its unicode escape.
// uses-cert: stamp GOLD 6529-97CE-A63D-83D4
void appendControl(std::string& out, unsigned char code) noexcept
{
    out += kJsonUnicodePrefix;
    out += kJsonHexDigits[code >> kJsonNibbleBits];
    out += kJsonHexDigits[code & kJsonNibbleMask];
}

/// Appends one character, escaped when a JSON string cannot hold it as is.
// uses-cert: stamp GOLD A21C-A4D4-C5DD-0EB7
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

// uses-cert: stamp GOLD 5F91-DDE2-004F-A0A7
void JsonObjectBuilder::addText(std::string_view name, std::string_view text)
{
    addMember(name, quoteJsonText(text));
}

// uses-cert: stamp GOLD C04F-CE35-1BD9-8583
void JsonObjectBuilder::addNumber(std::string_view name, std::uint64_t value)
{
    addMember(name, std::to_string(value));
}

// uses-cert: stamp GOLD 611A-C5A5-471B-F8D9
void JsonObjectBuilder::addLiteral(std::string_view name,
                                   std::string_view literal)
{
    addMember(name, literal);
}

// uses-cert: stamp GOLD E61C-2FFB-5A53-B358
std::string JsonObjectBuilder::str() const
{
    return kJsonObjectOpen + members_ + kJsonObjectClose;
}

// uses-cert: stamp GOLD C532-96F4-358A-6E21
std::size_t JsonObjectBuilder::size() const
{
    return members_.size() + sizeof(kJsonObjectOpen) - 1 +
           sizeof(kJsonObjectClose) - 1;
}

// uses-cert: stamp GOLD 5E83-3E8B-D098-209B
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
