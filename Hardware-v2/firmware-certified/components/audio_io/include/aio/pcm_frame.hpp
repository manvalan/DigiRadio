// uses-cert: stamp-file GOLD 80E1-B6E0-1BE4-4697
/// @file
/// Samples of the stereo bus and how many of them move.
#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace aio {

/// One channel of one instant: signed, aligned to the top of 32 bits.
// uses-cert: stamp GOLD 4897-BE4F-FF07-28AE
class PcmSample {
public:
    /// Every 32 bit value is a sample.
    // uses-cert: stamp GOLD C17C-547F-922C-AF5D
    constexpr explicit PcmSample(std::int32_t value) noexcept : value_{value}
    {
    }

    /// The value, as the bus carries it.
    // uses-cert: stamp GOLD D91C-0E41-4BF1-C526
    [[nodiscard]] constexpr std::int32_t value() const noexcept
    {
        return value_;
    }

    /// Same value.
    [[nodiscard]] constexpr bool operator==(
        const PcmSample&) const noexcept = default;

private:
    std::int32_t value_;
};

/// Left and right of one instant; silence until set.
// uses-cert: stamp GOLD 9116-8BE8-8A18-19C5
struct PcmFrame {
    /// Left channel.
    PcmSample left{0};
    /// Right channel.
    PcmSample right{0};

    /// Same samples.
    bool operator==(const PcmFrame&) const = default;
};

// The driver moves buffers of frames as raw words, left then right.
static_assert(sizeof(PcmFrame) == 2 * sizeof(std::int32_t));
static_assert(std::is_standard_layout_v<PcmFrame>);
static_assert(std::is_trivially_copyable_v<PcmFrame>);

/// A number of frames.
// uses-cert: stamp GOLD 53C3-9784-3100-48D7
class FrameCount {
public:
    /// Builds the count.
    // uses-cert: stamp GOLD AFAE-3DFA-34D7-B4EB
    constexpr explicit FrameCount(std::size_t count) noexcept : count_{count}
    {
    }

    /// The number of frames.
    // uses-cert: stamp GOLD CFC5-A168-E61B-38A1
    [[nodiscard]] constexpr std::size_t value() const noexcept
    {
        return count_;
    }

    /// Same count.
    [[nodiscard]] constexpr bool operator==(
        const FrameCount&) const noexcept = default;

private:
    std::size_t count_;
};

}  // namespace aio
