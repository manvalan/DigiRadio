// uses-cert: stamp-file GOLD 914A-0C50-4571-6CCF
/// @file
/// Station names.

#include "radio/station_text.hpp"

#include <algorithm>

namespace radio {

namespace {

/// The lower case of an ASCII letter, any other byte as it is.
// uses-cert: stamp GOLD 0954-787C-52D0-1680
char folded(char each) noexcept
{
    const bool upper = each >= 'A' && each <= 'Z';
    return upper ? static_cast<char>(each - 'A' + 'a') : each;
}

/// Whether the byte is an ASCII control character.
// uses-cert: stamp GOLD 3165-6A97-E73B-4F6E
bool isControl(char each) noexcept
{
    const auto value = static_cast<unsigned char>(each);
    return value < static_cast<unsigned char>(' ') ||
           value == static_cast<unsigned char>('\x7F');
}

}  // namespace

// uses-cert: stamp GOLD 452C-36B7-2DC5-2015
RadioResult<StationText> StationText::make(std::string_view text) noexcept
{
    if (text.size() > kStationTextBytes ||
        std::ranges::any_of(text, isControl)) {
        return std::unexpected(RadioError::BadArgument);
    }
    StationText made;
    std::ranges::copy(text, made.bytes_.begin());
    made.size_ = text.size();
    return made;
}

// uses-cert: stamp GOLD 3D69-C4CB-1AF2-C3E3
StationText StationText::fitted(std::string_view text) noexcept
{
    return make(text).value_or(StationText{});
}

// uses-cert: stamp GOLD B96D-A9A2-C531-EFD2
std::string_view StationText::text() const noexcept
{
    return {bytes_.data(), size_};
}

// uses-cert: stamp GOLD DF39-A17B-09B1-998E
bool StationText::isEmpty() const noexcept
{
    return size_ == 0;
}

// uses-cert: stamp GOLD AB81-E9BF-FE00-EC02
bool StationText::contains(const StationText& part) const noexcept
{
    const auto found = std::ranges::search(
        text(), part.text(),
        [](char left, char right) { return folded(left) == folded(right); });
    return part.isEmpty() || !found.empty();
}

}  // namespace radio
