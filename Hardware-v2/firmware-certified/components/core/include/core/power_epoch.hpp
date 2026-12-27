// uses-cert: stamp-file GOLD 990C-050B-DB01-94D2
/// @file
/// Which power-up of a supply something belongs to.
#pragma once

#include <cstdint>
#include <utility>

namespace core {

/// Who caused a power-up of the analog supply.
enum class PoweredBy : std::uint8_t {
    /// A person, a stored preference, or anyone but an alarm.
    Other,
    /// An alarm: what plays is the alarm's, not the restored choice.
    Alarm,
};

/// An epoch of the analog supply. Epochs only tell whether two things saw
/// the same power-up, and who caused it: they have no order and no number.
/// Both live in one 32-bit word, so that an atomic epoch is read whole,
/// never a new epoch with the cause of the one before.
// uses-cert: stamp GOLD 65CE-DE34-0D9A-3A0B
class PowerEpoch {
public:
    /// The epoch of the first power-up.
    // uses-cert: stamp GOLD E615-330A-629B-66F4
    [[nodiscard]] static constexpr PowerEpoch first() noexcept
    {
        return PowerEpoch(0);
    }

    /// The epoch after this one, of a power-up an alarm did not cause.
    // uses-cert: stamp GOLD D6B8-C248-EBF3-CD50
    [[nodiscard]] constexpr PowerEpoch next() const noexcept
    {
        return next(PoweredBy::Other);
    }

    /// The epoch after this one, of a power-up caused so. The count, in the
    /// bits above the lowest, wraps, as only equality matters.
    // uses-cert: stamp GOLD D2A7-F988-69EA-B347
    [[nodiscard]] constexpr PowerEpoch next(PoweredBy cause) const noexcept
    {
        const std::uint32_t count = (word_ >> 1) + 1;
        return PowerEpoch((count << 1) | std::to_underlying(cause));
    }

    /// Who caused this power-up; the first one is nobody's alarm.
    // uses-cert: stamp GOLD 637D-0C2B-1E8C-097F
    [[nodiscard]] constexpr PoweredBy poweredBy() const noexcept
    {
        return static_cast<PoweredBy>(word_ & 1U);
    }

    /// Same epoch.
    [[nodiscard]] constexpr bool operator==(
        const PowerEpoch &) const noexcept = default;

private:
    // uses-cert: stamp GOLD E656-5471-1CAA-33C9
    constexpr explicit PowerEpoch(std::uint32_t word) noexcept
        : word_(word)
    {
    }

    /// The count of power-ups shifted left by one, and the cause in bit 0.
    std::uint32_t word_;
};

}  // namespace core
