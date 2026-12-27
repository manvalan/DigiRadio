// uses-cert: stamp-file GOLD 010E-AF87-A6D7-47C6
/// @file
/// Port of the writes the trial image keeps, to send after the plan of a
/// band.
#pragma once

#include <cstddef>

#include "radio/band.hpp"
#include "radio/property.hpp"
#include "radio/property_address.hpp"

namespace radio {

/// The properties written by hand that every boot of a band sends right
/// after its plan. Only the radio task uses it.
// uses-cert: stamp GOLD C27F-11A5-8BBD-35A7
class IPropertyWrites {
public:
    /// Lets the concrete writes release their resources.
    virtual ~IPropertyWrites() = default;

    /// How many properties follow the plan of the band.
    [[nodiscard]] virtual std::size_t count(Band band) const = 0;

    /// The property at index, which is below count(band).
    [[nodiscard]] virtual Property at(Band band, std::size_t index) const = 0;

    /// Whether the band can keep a write of this address.
    [[nodiscard]] virtual bool hasRoom(Band band,
                                       PropertyAddress address) const = 0;

    /// Keeps a write the chip accepted; a new value of an address that is
    /// kept replaces the old one. Call only when hasRoom() is true.
    virtual void adopt(Band band, PropertyAddress address,
                       PropertyWord word) = 0;

    /// Forgets every write of both bands.
    virtual void clear() = 0;
};

}  // namespace radio
