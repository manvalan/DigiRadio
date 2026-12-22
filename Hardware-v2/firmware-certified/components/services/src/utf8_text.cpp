// uses-cert: stamp-file GOLD CA2F-A42A-634A-7F37
/// @file
/// UTF-8 text checked one sequence at a time.

#include "svc/utf8_text.hpp"

#include <algorithm>
#include <cstddef>
#include <string_view>

#include "svc/utf8_constants.hpp"

namespace svc {

namespace {

// uses-cert: stamp GOLD A409-30EA-751B-FEE1
bool isBetween(char byte, unsigned char low, unsigned char high) noexcept
{
    const auto value = static_cast<unsigned char>(byte);
    return value >= low && value <= high;
}

// uses-cert: stamp GOLD 1110-0CA4-2DE2-495A
bool isControlByte(char byte) noexcept
{
    return static_cast<unsigned char>(byte) < kFirstPrintableByte ||
           static_cast<unsigned char>(byte) == kDeleteByte;
}

/// Whether the bytes after the first one fit the form.
// uses-cert: stamp GOLD B183-7D5E-7E94-6B43
bool hasTail(std::string_view sequence, const Utf8Form& form) noexcept
{
    if (sequence.size() == 1) {
        return true;
    }
    return isBetween(sequence[1], form.secondLow, form.secondHigh) &&
           std::ranges::all_of(sequence.substr(2), [](char byte) {
               return isBetween(byte, kUtf8ContinuationLow,
                                kUtf8ContinuationHigh);
           });
}

/// Length of the sequence that starts the text, or 0 when it is broken.
// uses-cert: stamp GOLD 9C38-56DA-302F-59C8
std::size_t sequenceLength(std::string_view text) noexcept
{
    const auto form =
        std::ranges::find_if(kUtf8Forms, [text](const Utf8Form& candidate) {
            return isBetween(text.front(), candidate.leadLow,
                             candidate.leadHigh);
        });
    if (form == kUtf8Forms.end() || form->length > text.size()) {
        return 0;
    }
    return hasTail(text.substr(0, form->length), *form) ? form->length : 0;
}

}  // namespace

// uses-cert: stamp GOLD CB7A-87B0-4696-CBD3
bool isPrintableUtf8(std::string_view text) noexcept
{
    if (std::ranges::any_of(text, isControlByte)) {
        return false;
    }
    while (!text.empty()) {
        const std::size_t length = sequenceLength(text);
        if (length == 0) {
            return false;
        }
        text.remove_prefix(length);
    }
    return true;
}

}  // namespace svc
