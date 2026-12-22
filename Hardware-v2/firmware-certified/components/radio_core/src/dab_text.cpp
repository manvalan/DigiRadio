// uses-cert: stamp-file GOLD 3D3B-E2EB-1ED9-00E6
/// @file
/// Decoding of the DAB texts.

#include "radio/dab_text.hpp"

#include <cstdint>

#include "radio/ebu_latin_constants.hpp"
#include "radio/radio_constants.hpp"

namespace radio {

namespace {

/// One decoded character and the bytes it took.
// uses-cert: stamp GOLD 96DA-EC82-3B4D-D992
struct Decoded {
    char32_t codePoint;
    std::size_t bytes;
};

/// What stands for one wrong byte.
constexpr Decoded kWrongByte{kReplacementChar, 1};

/// Bytes of the character that starts with lead; 0 when none does.
// uses-cert: stamp GOLD D148-355F-5B56-5591
std::size_t lengthFor(std::uint8_t lead) noexcept
{
    for (std::size_t index = 0; index < kUtf8MaxBytes; ++index) {
        if ((lead & kUtf8LeadMask[index]) == kUtf8LeadTag[index]) {
            return index + 1;
        }
    }
    return 0;
}

/// Whether the value is what a character of that length may hold.
// uses-cert: stamp GOLD A2A3-C962-D2E2-A043
bool isWellFormed(char32_t codePoint, std::size_t length) noexcept
{
    const bool surrogate =
        codePoint >= kSurrogateFirst && codePoint <= kSurrogateLast;
    return !surrogate && codePoint <= kLastCodePoint &&
           codePoint >= kUtf8LowestOfLength[length - 1];
}

/// The character made of exactly these bytes.
// uses-cert: stamp GOLD BC67-9FEB-0F13-329C
Decoded assembled(std::span<const std::byte> bytes) noexcept
{
    const auto lead = std::to_integer<std::uint8_t>(bytes.front());
    char32_t value = lead & static_cast<std::uint8_t>(
                                ~kUtf8LeadMask[bytes.size() - 1]);
    for (const std::byte tail : bytes.subspan(1)) {
        const auto bits = std::to_integer<std::uint8_t>(tail);
        if ((bits & kUtf8TailMask) != kUtf8TailTag) {
            return kWrongByte;
        }
        value = (value << kUtf8TailWidth) | (bits & kUtf8TailBits);
    }
    return isWellFormed(value, bytes.size()) ? Decoded{value, bytes.size()}
                                             : kWrongByte;
}

/// The first character of a UTF-8 text that is not empty.
// uses-cert: stamp GOLD F609-7FB9-5773-E81F
Decoded firstUtf8(std::span<const std::byte> raw) noexcept
{
    const std::size_t length =
        lengthFor(std::to_integer<std::uint8_t>(raw.front()));
    if (length == 0 || length > raw.size()) {
        return kWrongByte;
    }
    return assembled(raw.first(length));
}

// uses-cert: stamp GOLD BB8E-08D6-7BC9-E084
void addEbuLatin(CodePoints& out, std::span<const std::byte> raw) noexcept
{
    for (const std::byte each : raw) {
        out.push(kEbuLatin[std::to_integer<std::uint8_t>(each)]);
    }
}

/// Big endian pairs; a byte left over is no character.
// uses-cert: stamp GOLD D404-2E5E-BDF3-882B
void addUcs2(CodePoints& out, std::span<const std::byte> raw) noexcept
{
    for (; raw.size() >= kUcs2Bytes; raw = raw.subspan(kUcs2Bytes)) {
        const auto high = std::to_integer<char32_t>(raw.front());
        const auto low = std::to_integer<char32_t>(raw[1]);
        out.push((high << kBitsPerByte) | low);
    }
    if (!raw.empty()) {
        out.push(kReplacementChar);
    }
}

// uses-cert: stamp GOLD CAE0-0A03-B59E-ED21
void addUtf8(CodePoints& out, std::span<const std::byte> raw) noexcept
{
    while (!raw.empty()) {
        const Decoded next = firstUtf8(raw);
        out.push(next.codePoint);
        raw = raw.subspan(next.bytes);
    }
}

}  // namespace

// uses-cert: stamp GOLD 79D6-45DD-4F60-7316
RadioResult<DabCharset> makeDabCharset(std::uint8_t nibble) noexcept
{
    switch (nibble) {
    case kCharsetNibbleEbuLatin:
        return DabCharset::EbuLatin;
    case kCharsetNibbleUcs2:
        return DabCharset::Ucs2;
    case kCharsetNibbleUtf8:
        return DabCharset::Utf8;
    default:
        return std::unexpected(RadioError::BadReply);
    }
}

// uses-cert: stamp GOLD 4731-E5AE-F405-1820
void CodePoints::push(char32_t codePoint) noexcept
{
    if (size_ < items_.size()) {
        items_[size_++] = codePoint;
    }
}

// uses-cert: stamp GOLD 818C-A95D-CE7B-DE09
std::span<const char32_t> CodePoints::view() const noexcept
{
    return std::span(items_).first(size_);
}

// uses-cert: stamp GOLD E0CF-B429-949E-FC3B
CodePoints decodeCodePoints(std::span<const std::byte> raw,
                            DabCharset charset) noexcept
{
    CodePoints out;
    if (charset == DabCharset::EbuLatin) {
        addEbuLatin(out, raw);
    } else if (charset == DabCharset::Ucs2) {
        addUcs2(out, raw);
    } else {
        addUtf8(out, raw);
    }
    return out;
}

// uses-cert: stamp GOLD 0DCE-727B-D52C-53E7
std::optional<char32_t> displayed(char32_t codePoint) noexcept
{
    if (codePoint == kTextPadding || codePoint == kTextWordBreak) {
        return std::nullopt;
    }
    if (codePoint == kTextLineBreak || codePoint == kTextHeadlineEnd) {
        return U' ';
    }
    return codePoint;
}

}  // namespace radio
