// uses-cert: stamp-file GOLD 179D-BE9D-CF98-8092
/// @file
/// Port for one SPI transaction with the self boot EEPROM U14.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "dsp/u14_types.hpp"

namespace dsp {

/// Transactions with U14. It can only ask and listen: nothing in it sends
/// data to be stored.
// uses-cert: stamp GOLD A1A8-0E7C-84F9-FC13
class IU14Link {
public:
    /// Lets the concrete link release its resources.
    virtual ~IU14Link() = default;

    /// Selects the chip, sends the command, fills the reply and deselects.
    [[nodiscard]] virtual std::expected<void, U14Error> receive(
        std::span<const std::uint8_t> command,
        std::span<std::uint8_t> reply) = 0;
};

}  // namespace dsp
