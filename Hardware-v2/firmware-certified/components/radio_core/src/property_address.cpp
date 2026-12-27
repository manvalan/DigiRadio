// uses-cert: stamp-file GOLD C71C-6EC1-6286-2E66
/// @file
/// Any property of the Si4684 as the trial image reads and writes it.

#include "radio/property_address.hpp"

#include <algorithm>

#include "radio/trial_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 31E1-07CD-A769-6633
PropertyAddress::PropertyAddress(std::uint16_t raw) noexcept : raw_(raw) {}

// uses-cert: stamp GOLD 99E9-E6C7-A6AD-B424
PropertyAddress PropertyAddress::readable(std::uint16_t raw) noexcept
{
    return PropertyAddress(raw);
}

// uses-cert: stamp GOLD C6E1-BD58-ADA6-66BE
std::expected<PropertyAddress, TrialError> PropertyAddress::writable(
    std::uint16_t raw) noexcept
{
    if (std::ranges::contains(kProtectedProperties, raw)) {
        return std::unexpected(TrialError::Protected);
    }
    return PropertyAddress(raw);
}

// uses-cert: stamp GOLD EFB4-F57F-4830-DCD8
std::uint16_t PropertyAddress::raw() const noexcept
{
    return raw_;
}

// uses-cert: stamp GOLD 8471-362E-50FF-A16C
PropertyWord::PropertyWord(std::uint16_t raw) noexcept : raw_(raw) {}

// uses-cert: stamp GOLD DECC-4846-1634-4A85
std::uint16_t PropertyWord::raw() const noexcept
{
    return raw_;
}

// uses-cert: stamp GOLD 5CC0-4543-4394-EB3D
Property RawProperties::of(PropertyAddress address, PropertyWord word) noexcept
{
    return Property(static_cast<PropertyId>(address.raw()),
                    PropertyValue(word.raw()));
}

}  // namespace radio
