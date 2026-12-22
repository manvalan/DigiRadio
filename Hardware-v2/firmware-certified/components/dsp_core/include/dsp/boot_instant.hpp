// uses-cert: stamp-file GOLD 0CC0-4117-45D9-29C1
/// @file
/// Instant since boot, the time of the DSP code. A type of its own until
/// core::Instant exists.
#pragma once

#include <chrono>
#include <compare>

namespace dsp {

/// A point in time, in milliseconds since boot, wide enough never to wrap.
// uses-cert: stamp GOLD 5C90-B0FA-9B5D-9353
class BootInstant {
public:
    /// The instant of boot.
    constexpr BootInstant() noexcept = default;

    /// The instant this long after boot.
    // uses-cert: stamp GOLD 8D08-1D1C-1AF6-C5EE
    explicit constexpr BootInstant(
        std::chrono::milliseconds sinceBoot) noexcept
        : sinceBoot_(sinceBoot) {}

    /// Time from boot to this instant.
    [[nodiscard]] constexpr std::chrono::milliseconds
    // uses-cert: stamp GOLD 2A60-9BB0-7880-76DE
    sinceBoot() const noexcept
    {
        return sinceBoot_;
    }

    /// The instant this much later.
    [[nodiscard]] constexpr BootInstant
    // uses-cert: stamp GOLD 9E51-47D6-BEF2-4DC9
    after(std::chrono::milliseconds wait) const noexcept
    {
        return BootInstant{sinceBoot_ + wait};
    }

    /// Time passed from the earlier instant to this one.
    [[nodiscard]] constexpr std::chrono::milliseconds
    // uses-cert: stamp GOLD 6CC2-565A-20B3-D26D
    since(BootInstant earlier) const noexcept
    {
        return sinceBoot_ - earlier.sinceBoot_;
    }

    /// Order in time.
    constexpr auto operator<=>(const BootInstant&) const noexcept = default;

private:
    std::chrono::milliseconds sinceBoot_{};
};

}  // namespace dsp
