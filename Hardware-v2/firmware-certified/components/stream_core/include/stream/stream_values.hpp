// uses-cert: stamp-file GOLD 593E-DDB1-0BE2-6E5A
/// @file
/// Numbers of a stream, each inside its range by construction.
#pragma once

#include <cstdint>
#include <expected>
#include <string_view>

#include "core/bounded.hpp"
#include "core/quantity.hpp"
#include "stream/stream_constants.hpp"

namespace stream {

/// Why an icy-metaint header is refused.
enum class IcyIntervalError : std::uint8_t {
    /// Not only digits.
    NotANumber,
    /// More than kMaxIcyInterval.
    TooLarge,
};

/// Audio bytes between two blocks of ICY metadata; none() is a stream
/// without ICY.
// uses-cert: stamp GOLD 0BBB-F920-D9BF-EE8F
class IcyMetaInterval {
public:
    /// A stream without ICY.
    [[nodiscard]] static IcyMetaInterval none() noexcept;

    /// The interval written in the icy-metaint header; "0" is none().
    [[nodiscard]] static std::expected<IcyMetaInterval, IcyIntervalError>
    parse(std::string_view header) noexcept;

    /// Whether the stream carries metadata.
    [[nodiscard]] bool present() const noexcept;

    /// The audio bytes between two blocks; 0 without ICY.
    [[nodiscard]] core::Size<core::bytes> bytes() const noexcept;

private:
    explicit IcyMetaInterval(std::uint32_t count) noexcept;

    std::uint32_t count_;
};

/// Why a level and a capacity make no ring.
enum class RingError : std::uint8_t {
    /// A negative amount.
    Negative,
    /// A ring larger than kMaxRingBytes.
    CapacityAboveLimit,
    /// More bytes in the ring than it holds.
    LevelAboveCapacity,
};

/// How full the ring is: 0 <= level <= capacity <= kMaxRingBytes.
// uses-cert: stamp GOLD A29F-34B9-74CE-F3F5
class RingBytes {
public:
    /// The checked pair.
    [[nodiscard]] static std::expected<RingBytes, RingError> make(
        core::Size<core::bytes> level,
        core::Size<core::bytes> capacity) noexcept;

    /// The bytes waiting in the ring.
    [[nodiscard]] core::Size<core::bytes> level() const noexcept;

    /// The bytes the ring can hold.
    [[nodiscard]] core::Size<core::bytes> capacity() const noexcept;

private:
    RingBytes(core::Size<core::bytes> level,
              core::Size<core::bytes> capacity) noexcept;

    core::Size<core::bytes> level_;
    core::Size<core::bytes> capacity_;
};

/// A sample rate of MPEG audio or AAC.
// uses-cert: stamp GOLD 410F-C1D6-B51D-9481
class SampleRate {
public:
    /// The rate, or why it is none of kSampleRates.
    [[nodiscard]] static std::expected<SampleRate, core::RangeError> make(
        core::Frequency<core::Hz> rate) noexcept;

    /// The rate.
    [[nodiscard]] core::Frequency<core::Hz> value() const noexcept;

    /// Same rate.
    [[nodiscard]] bool operator==(const SampleRate& other) const noexcept;

private:
    explicit SampleRate(core::Frequency<core::Hz> rate) noexcept;

    core::Frequency<core::Hz> rate_;
};

/// Mono or stereo.
using ChannelCount = core::Bounded<std::uint8_t, ChannelRange>;

/// The bitrate a station declares, in kbit/s; only for the health.
using BitrateKbps = core::Bounded<std::uint16_t, BitrateRange>;

/// The correction of the drift, never beyond kMaxDriftPpm either way.
// uses-cert: stamp GOLD A7A2-6E5D-2635-812E
class DriftPpm {
public:
    /// The nearest correction allowed.
    [[nodiscard]] static DriftPpm clamped(
        core::Deviation<core::ppm> wanted) noexcept;

    /// The correction.
    [[nodiscard]] core::Deviation<core::ppm> value() const noexcept;

private:
    explicit DriftPpm(core::Deviation<core::ppm> value) noexcept;

    core::Deviation<core::ppm> value_;
};

}  // namespace stream
