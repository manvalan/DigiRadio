// uses-cert: stamp-file GOLD ABF5-B63D-763C-1AD7
/// @file
/// The properties a fake chip holds: the last value written to each one.
#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <span>

#include "core/little_endian.hpp"
#include "scan_test_constants.hpp"

namespace radio_test {

/// Keeps every SET_PROPERTY the chip is written, as the chip would.
// uses-cert: stamp GOLD 3E18-36CC-A736-CDBE
class FakePropertyRegister {
public:
    /// Takes the command the chip was written.
    // uses-cert: stamp GOLD BF17-1420-71A9-DE9D
    void note(std::span<const std::uint8_t> out)
    {
        if (out.front() != kBandSetPropertyOp) {
            return;
        }
        values_[core::readU16Le(out, kBandPropertyLowAt)] =
            core::readU16Le(out, kBandValueAt);
    }

    /// The value the property holds; none if it was never written.
    // uses-cert: stamp GOLD 85BB-6DE9-335F-20AF
    [[nodiscard]] std::optional<std::uint16_t> valueOf(
        std::uint16_t id) const
    {
        const auto found = values_.find(id);
        if (found == values_.end()) {
            return std::nullopt;
        }
        return found->second;
    }

    /// Forgets every value, so that the next ones are new writes.
    // uses-cert: stamp GOLD 2691-2EB2-B948-A6DC
    void forget() noexcept { values_.clear(); }

private:
    std::map<std::uint16_t, std::uint16_t> values_;
};

}  // namespace radio_test
