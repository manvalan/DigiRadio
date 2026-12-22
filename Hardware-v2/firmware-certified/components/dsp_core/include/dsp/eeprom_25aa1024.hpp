// uses-cert: stamp-file GOLD E26B-56B7-126C-04FE
/// @file
/// The read instructions of the 25AA1024 (DS20001836J).
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "dsp/u14_link.hpp"
#include "dsp/u14_types.hpp"

namespace dsp {

/// The chip behind a link. It has no write instruction: reading U14 can never
/// change it.
// uses-cert: stamp GOLD B464-970C-E404-FA0A
class Eeprom25aa1024 {
public:
    /// Uses the link, which must outlive this object.
    // uses-cert: stamp GOLD FA72-00B4-3556-20D0
    explicit Eeprom25aa1024(IU14Link& link) noexcept : link_(link) {}

    /// The electronic signature (0xAB), whatever it is.
    [[nodiscard]] std::expected<U14Signature, U14Error> signature();

    /// The status register (0x05).
    [[nodiscard]] std::expected<U14Status, U14Error> status();

    /// Fills the buffer from the address (0x03), in one transaction.
    [[nodiscard]] std::expected<void, U14Error> read(
        U14Address at, std::span<std::uint8_t> out);

private:
    IU14Link& link_;
};

}  // namespace dsp
