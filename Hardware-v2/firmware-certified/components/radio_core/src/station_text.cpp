// uses-cert: stamp-file GOLD 2476-FEF4-528E-36BF
/// @file
/// Station names.

#include "radio/station_text.hpp"

#include <algorithm>

namespace radio {

namespace {

/// The lower case of an ASCII letter, any other byte as it is.
// uses-cert: stamp GOLD 47A7-7D59-F924-329E
char folded(char each) noexcept
{
    const bool upper = each >= 'A' && each <= 'Z';
    return upper ? static_cast<char>(each - 'A' + 'a') : each;
}

/// Whether the byte is an ASCII control character.
// uses-cert: stamp GOLD 1E18-1597-293D-CEC2
bool isControl(char each) noexcept
{
    const auto value = static_cast<unsigned char>(each);
    return value < static_cast<unsigned char>(' ') ||
           value == static_cast<unsigned char>('\x7F');
}

}  // namespace

// uses-cert: stamp GOLD 023B-D601-AEFE-A043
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

// uses-cert: stamp GOLD D52F-3894-A31C-61FC
StationText StationText::fitted(std::string_view text) noexcept
{
    return make(text).value_or(StationText{});
}

// uses-cert: stamp GOLD 3F73-AB01-02A9-1BD1
std::string_view StationText::text() const noexcept
{
    return {bytes_.data(), size_};
}

// uses-cert: stamp GOLD 9C26-090E-5F7B-C6DE
bool StationText::isEmpty() const noexcept
{
    return size_ == 0;
}

// uses-cert: stamp GOLD 1C09-5150-319D-6F66
bool StationText::contains(const StationText& part) const noexcept
{
    const auto found = std::ranges::search(
        text(), part.text(),
        [](char left, char right) { return folded(left) == folded(right); });
    return part.isEmpty() || !found.empty();
}

}  // namespace radio
