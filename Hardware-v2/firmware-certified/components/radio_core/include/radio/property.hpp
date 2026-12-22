// uses-cert: stamp-file GOLD 4907-D1FB-523B-B6FF
/// @file
/// A setting of the running firmware of the Si4684: identifier and value.
#pragma once

#include <cstddef>
#include <cstdint>

#include "radio/property_constants.hpp"
#include "radio/radio_constants.hpp"

namespace radio {

class InterruptProperties;
class DigitalAudioProperties;
class FrontEndProperties;
class FmProperties;
class DabProperties;

/// The 16-bit code of a property, readable only as the two bytes that go
/// on the bus. Only the property factories can make one.
// uses-cert: stamp GOLD 411D-3A77-8412-E5AB
class PropertyValue {
public:
    /// Low byte, sent first.
    // uses-cert: stamp GOLD 7752-5BAD-27CF-26D5
    [[nodiscard]] constexpr std::byte low() const noexcept
    {
        return static_cast<std::byte>(bits_ & kByteMask);
    }

    /// High byte, sent second.
    // uses-cert: stamp GOLD 4C2D-A620-5E70-F426
    [[nodiscard]] constexpr std::byte high() const noexcept
    {
        return static_cast<std::byte>(bits_ >> kBitsPerByte);
    }

private:
    friend class InterruptProperties;
    friend class DigitalAudioProperties;
    friend class FrontEndProperties;
    friend class FmProperties;
    friend class DabProperties;

    // uses-cert: stamp GOLD 6976-812A-3265-6214
    constexpr explicit PropertyValue(std::uint16_t bits) noexcept
        : bits_(bits)
    {
    }

    std::uint16_t bits_;
};

/// Identifier and value that belong together.
// uses-cert: stamp GOLD 1579-E03A-3C1E-4618
class Property {
public:
    /// Which property is set.
    // uses-cert: stamp GOLD EF4A-A388-A08B-DEE8
    [[nodiscard]] constexpr PropertyId id() const noexcept { return id_; }

    /// What it is set to.
    // uses-cert: stamp GOLD F7A0-7509-56FA-5A7E
    [[nodiscard]] constexpr PropertyValue value() const noexcept
    {
        return value_;
    }

private:
    friend class InterruptProperties;
    friend class DigitalAudioProperties;
    friend class FrontEndProperties;
    friend class FmProperties;
    friend class DabProperties;

    // uses-cert: stamp GOLD 9508-CCF9-DB2D-B59B
    constexpr Property(PropertyId id, PropertyValue value) noexcept
        : id_(id), value_(value)
    {
    }

    PropertyId id_;
    PropertyValue value_;
};

}  // namespace radio
