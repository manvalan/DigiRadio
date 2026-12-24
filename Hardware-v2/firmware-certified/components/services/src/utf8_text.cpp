// uses-cert: stamp-file GOLD D0E2-E841-EA22-53F6
/// @file
/// UTF-8 text checked one sequence at a time.

#include "svc/utf8_text.hpp"

#include <algorithm>
#include <cstddef>
#include <string_view>

#include "svc/utf8_constants.hpp"

namespace svc {

namespace {

// uses-cert: stamp GOLD 016D-9EDB-D526-2896
bool isBetween(char byte, unsigned char low, unsigned char high) noexcept
{
    const auto value = static_cast<unsigned char>(byte);
    return value >= low && value <= high;
}

// uses-cert: stamp GOLD 00C0-3282-A354-7074
bool isControlByte(char byte) noexcept
{
    return static_cast<unsigned char>(byte) < kFirstPrintableByte ||
           static_cast<unsigned char>(byte) == kDeleteByte;
}

/// Whether the bytes after the first one fit the form.
// uses-cert: stamp GOLD BA65-EB99-4349-1E6A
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
// uses-cert: stamp GOLD 40B8-8675-5AA4-E5F7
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

// uses-cert: stamp GOLD A7EE-3667-3EDB-2C0C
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
