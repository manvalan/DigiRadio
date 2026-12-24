// uses-cert: stamp-file GOLD 5E0D-DD10-7301-4821
/// @file
/// Samples of the stereo bus and how many of them move.
#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace aio {

/// One channel of one instant: signed, aligned to the top of 32 bits.
// uses-cert: stamp GOLD D70A-1176-00E0-2658
class PcmSample {
public:
    /// Every 32 bit value is a sample.
    // uses-cert: stamp GOLD 0ABB-5EB2-56F5-B0A9
    constexpr explicit PcmSample(std::int32_t value) noexcept : value_{value}
    {
    }

    /// The value, as the bus carries it.
    // uses-cert: stamp GOLD 6EAD-9364-400D-0163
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
// uses-cert: stamp GOLD 4C6F-5D8C-A0E9-9C94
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
// uses-cert: stamp GOLD 2F4C-43D1-9DC4-989F
class FrameCount {
public:
    /// Builds the count.
    // uses-cert: stamp GOLD 7AFA-2635-9F2B-A4B0
    constexpr explicit FrameCount(std::size_t count) noexcept : count_{count}
    {
    }

    /// The number of frames.
    // uses-cert: stamp GOLD 2A50-1BBA-395B-0D86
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
