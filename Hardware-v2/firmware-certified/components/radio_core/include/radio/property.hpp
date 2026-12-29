// uses-cert: stamp-file GOLD 567B-E260-6D26-1E06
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
class FmAcfProperties;
class DabProperties;

/// The 16-bit code of a property, readable only as the two bytes that go
/// on the bus. Only the property factories can make one.
// uses-cert: stamp GOLD 4109-BBB9-222B-941B
class PropertyValue {
public:
    /// Low byte, sent first.
    // uses-cert: stamp GOLD 987F-8C14-6650-394E
    [[nodiscard]] constexpr std::byte low() const noexcept
    {
        return static_cast<std::byte>(bits_ & kByteMask);
    }

    /// High byte, sent second.
    // uses-cert: stamp GOLD 4382-94E9-32BE-D932
    [[nodiscard]] constexpr std::byte high() const noexcept
    {
        return static_cast<std::byte>(bits_ >> kBitsPerByte);
    }

private:
    friend class InterruptProperties;
    friend class DigitalAudioProperties;
    friend class FrontEndProperties;
    friend class FmProperties;
    friend class FmAcfProperties;
    friend class DabProperties;

    // uses-cert: stamp GOLD 93FF-9AC9-D40B-91BB
    constexpr explicit PropertyValue(std::uint16_t bits) noexcept
        : bits_(bits)
    {
    }

    std::uint16_t bits_;
};

/// Identifier and value that belong together.
// uses-cert: stamp GOLD BE57-0CD5-38B0-5C6A
class Property {
public:
    /// Which property is set.
    // uses-cert: stamp GOLD E198-5522-BDBA-3737
    [[nodiscard]] constexpr PropertyId id() const noexcept { return id_; }

    /// What it is set to.
    // uses-cert: stamp GOLD AA46-CE84-55B7-4F7B
    [[nodiscard]] constexpr PropertyValue value() const noexcept
    {
        return value_;
    }

private:
    friend class InterruptProperties;
    friend class DigitalAudioProperties;
    friend class FrontEndProperties;
    friend class FmProperties;
    friend class FmAcfProperties;
    friend class DabProperties;

    // uses-cert: stamp GOLD EF53-7D7B-D4C3-0E6A
    constexpr Property(PropertyId id, PropertyValue value) noexcept
        : id_(id), value_(value)
    {
    }

    PropertyId id_;
    PropertyValue value_;
};

}  // namespace radio
