// uses-cert: stamp-file GOLD C165-DCD0-A168-B646
/// @file
/// Instant since boot, the time of the DSP code. A type of its own until
/// core::Instant exists.
#pragma once

#include <chrono>
#include <compare>

namespace dsp {

/// A point in time, in milliseconds since boot, wide enough never to wrap.
// uses-cert: stamp GOLD 2106-22B1-4CF6-4F4A
class BootInstant {
public:
    /// The instant of boot.
    constexpr BootInstant() noexcept = default;

    /// The instant this long after boot.
    // uses-cert: stamp GOLD 1C7E-C0EC-DB5C-5636
    explicit constexpr BootInstant(
        std::chrono::milliseconds sinceBoot) noexcept
        : sinceBoot_(sinceBoot) {}

    /// Time from boot to this instant.
    [[nodiscard]] constexpr std::chrono::milliseconds
    // uses-cert: stamp GOLD 1B7D-2AD1-0318-1FD6
    sinceBoot() const noexcept
    {
        return sinceBoot_;
    }

    /// The instant this much later.
    [[nodiscard]] constexpr BootInstant
    // uses-cert: stamp GOLD C662-B6FE-9D72-16A7
    after(std::chrono::milliseconds wait) const noexcept
    {
        return BootInstant{sinceBoot_ + wait};
    }

    /// Time passed from the earlier instant to this one.
    [[nodiscard]] constexpr std::chrono::milliseconds
    // uses-cert: stamp GOLD 41BF-9AE8-3AEE-5A73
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
