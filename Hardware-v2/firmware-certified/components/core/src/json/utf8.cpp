// uses-cert: stamp-file GOLD 8568-3F7F-A751-F4AA
/// @file
/// One well-formed UTF-8 sequence and the code point it writes.

#include <algorithm>

#include "core/json_constants.hpp"
#include "scan.hpp"

namespace core::json::detail {

namespace {

/// Whether the byte is one of the range.
// uses-cert: stamp GOLD C947-811E-39DF-751D
bool isWithin(char byte, ByteRange range)
{
    const auto value = static_cast<unsigned char>(byte);
    return value >= range.first && value <= range.last;
}

/// Whether the sequence, its first byte already matched, fits the form.
// uses-cert: stamp GOLD F1D8-3EAE-3BED-FCBD
bool fits(std::string_view sequence, const Utf8Form &form)
{
    if (sequence.size() < form.length ||
        !isWithin(sequence[1], form.second)) {
        return false;
    }
    return std::ranges::all_of(
        sequence.substr(2, form.length - 2),
        [](char byte) { return isWithin(byte, kContinuation); });
}

/// The code point of a sequence that fits a form.
// uses-cert: stamp GOLD AEBD-20EA-A438-D202
char32_t codePointOf(std::string_view sequence)
{
    const auto lead = static_cast<unsigned char>(sequence.front());
    char32_t point = lead & (kLeadPayload >> sequence.size());
    for (const char byte : sequence.substr(1)) {
        point = (point << kContinuationBits) |
                (static_cast<unsigned char>(byte) & kContinuationPayload);
    }
    return point;
}

}  // namespace

// uses-cert: stamp GOLD C2D5-F213-5345-0A12
Character takeUtf8(std::string_view &rest)
{
    const auto lead = static_cast<unsigned char>(rest.front());
    if (lead < kFirstNonAscii) {
        rest.remove_prefix(1);
        return lead;
    }
    const auto form = std::ranges::find_if(kUtf8Forms, [&](const auto &each) {
        return isWithin(rest.front(), each.lead);
    });
    if (form == kUtf8Forms.end() || !fits(rest, *form)) {
        return std::unexpected(SyntaxError::BadUtf8);
    }
    const std::string_view sequence = rest.substr(0, form->length);
    rest.remove_prefix(form->length);
    return codePointOf(sequence);
}

}  // namespace core::json::detail
