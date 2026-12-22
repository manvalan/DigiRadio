// uses-cert: stamp-file GOLD 2C35-CDB6-D931-6AB4
/// @file
/// Which power-up of a supply something belongs to.
#pragma once

#include <cstdint>

namespace core {

/// An epoch of the analog supply. Epochs only tell whether two things saw
/// the same power-up: they have no order and no number.
// uses-cert: stamp GOLD A6D9-DE43-B014-8249
class PowerEpoch {
public:
    /// The epoch of the first power-up.
    // uses-cert: stamp GOLD F0D5-B131-E4CD-F694
    [[nodiscard]] static constexpr PowerEpoch first() noexcept
    {
        return PowerEpoch(0);
    }

    /// The epoch of a supply that counts its power-ups.
    // uses-cert: stamp GOLD 01D6-0ECD-5689-B102
    [[nodiscard]] static constexpr PowerEpoch ofPowerUps(
        std::uint32_t powerUps) noexcept
    {
        return PowerEpoch(powerUps);
    }

    /// The epoch after this one; the count wraps, as only equality matters.
    // uses-cert: stamp GOLD 0AB6-0950-0174-0FAA
    [[nodiscard]] constexpr PowerEpoch next() const noexcept
    {
        return PowerEpoch(count_ + 1);
    }

    /// Same epoch.
    [[nodiscard]] constexpr bool operator==(
        const PowerEpoch &) const noexcept = default;

private:
    // uses-cert: stamp GOLD 89D7-CE75-7498-A747
    constexpr explicit PowerEpoch(std::uint32_t count) noexcept
        : count_(count)
    {
    }

    std::uint32_t count_;
};

}  // namespace core
