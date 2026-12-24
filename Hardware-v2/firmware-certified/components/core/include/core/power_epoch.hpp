// uses-cert: stamp-file GOLD 1B69-756C-75DB-9D00
/// @file
/// Which power-up of a supply something belongs to.
#pragma once

#include <cstdint>

namespace core {

/// An epoch of the analog supply. Epochs only tell whether two things saw
/// the same power-up: they have no order and no number.
// uses-cert: stamp GOLD 39E5-4489-88D1-F82D
class PowerEpoch {
public:
    /// The epoch of the first power-up.
    // uses-cert: stamp GOLD E615-330A-629B-66F4
    [[nodiscard]] static constexpr PowerEpoch first() noexcept
    {
        return PowerEpoch(0);
    }

    /// The epoch after this one; the count wraps, as only equality matters.
    // uses-cert: stamp GOLD 485F-91EF-1DEC-DF2F
    [[nodiscard]] constexpr PowerEpoch next() const noexcept
    {
        return PowerEpoch(count_ + 1);
    }

    /// Same epoch.
    [[nodiscard]] constexpr bool operator==(
        const PowerEpoch &) const noexcept = default;

private:
    // uses-cert: stamp GOLD 3781-E52C-5AC9-F5C6
    constexpr explicit PowerEpoch(std::uint32_t count) noexcept
        : count_(count)
    {
    }

    std::uint32_t count_;
};

}  // namespace core
