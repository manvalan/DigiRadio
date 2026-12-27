// uses-cert: stamp-file GOLD E66B-184C-C8CF-92D0
/// @file
/// Construction of the numbers of a stream.

#include "stream/stream_values.hpp"

#include <algorithm>

#include "stream/ascii_text.hpp"

namespace stream {

// uses-cert: stamp GOLD D169-5727-663F-B94A
IcyMetaInterval IcyMetaInterval::none() noexcept { return IcyMetaInterval(0); }

// uses-cert: stamp GOLD 8518-A513-E427-FDE9
std::expected<IcyMetaInterval, IcyIntervalError> IcyMetaInterval::parse(
    std::string_view header) noexcept
{
    const auto count = decimal(trimmed(header));
    if (!count) {
        return std::unexpected(IcyIntervalError::NotANumber);
    }
    if (*count > kMaxIcyInterval) {
        return std::unexpected(IcyIntervalError::TooLarge);
    }
    return IcyMetaInterval(*count);
}

// uses-cert: stamp GOLD FACF-5CFB-5FF0-733D
bool IcyMetaInterval::present() const noexcept { return count_ > 0; }

// uses-cert: stamp GOLD 6C9D-7FB8-60FA-0378
core::Size<core::bytes> IcyMetaInterval::bytes() const noexcept
{
    return core::Size<core::bytes>(count_);
}

// uses-cert: stamp GOLD 5666-D009-7E69-4F5F
IcyMetaInterval::IcyMetaInterval(std::uint32_t count) noexcept : count_(count)
{
}

// uses-cert: stamp GOLD 1EB4-75CD-84F0-534A
std::expected<RingBytes, RingError> RingBytes::make(
    core::Size<core::bytes> level, core::Size<core::bytes> capacity) noexcept
{
    if (level.value() < 0 || capacity.value() < 0) {
        return std::unexpected(RingError::Negative);
    }
    if (capacity.value() > kMaxRingBytes) {
        return std::unexpected(RingError::CapacityAboveLimit);
    }
    if (level.value() > capacity.value()) {
        return std::unexpected(RingError::LevelAboveCapacity);
    }
    return RingBytes(level, capacity);
}

// uses-cert: stamp GOLD CB26-BF72-9B46-8C3F
RingBytes::RingBytes(core::Size<core::bytes> level,
                     core::Size<core::bytes> capacity) noexcept
    : level_(level), capacity_(capacity)
{
}

// uses-cert: stamp GOLD A04D-5BBA-1780-A59B
core::Size<core::bytes> RingBytes::level() const noexcept { return level_; }

// uses-cert: stamp GOLD 8C6F-49BA-D0F0-F8A4
core::Size<core::bytes> RingBytes::capacity() const noexcept
{
    return capacity_;
}

// uses-cert: stamp GOLD 4489-E185-652D-2DCE
std::expected<SampleRate, core::RangeError> SampleRate::make(
    core::Frequency<core::Hz> rate) noexcept
{
    if (rate.value() < kSampleRates.front()) {
        return std::unexpected(core::RangeError::BelowMin);
    }
    if (rate.value() > kSampleRates.back()) {
        return std::unexpected(core::RangeError::AboveMax);
    }
    if (!std::ranges::binary_search(kSampleRates, rate.value())) {
        return std::unexpected(core::RangeError::Gap);
    }
    return SampleRate(rate);
}

// uses-cert: stamp GOLD EF57-4E56-DD1B-A8D5
SampleRate::SampleRate(core::Frequency<core::Hz> rate) noexcept : rate_(rate)
{
}

// uses-cert: stamp GOLD 3097-054B-6302-3526
core::Frequency<core::Hz> SampleRate::value() const noexcept { return rate_; }

// uses-cert: stamp GOLD 58FF-B82E-9CBE-6CDD
bool SampleRate::operator==(const SampleRate& other) const noexcept
{
    return rate_.value() == other.rate_.value();
}

// uses-cert: stamp GOLD 171C-BF92-4561-9ED0
DriftPpm DriftPpm::clamped(core::Deviation<core::ppm> wanted) noexcept
{
    return DriftPpm(core::Deviation<core::ppm>(
        std::clamp(wanted.value(), -kMaxDriftPpm, kMaxDriftPpm)));
}

// uses-cert: stamp GOLD D8C3-0A3D-26DE-E222
core::Deviation<core::ppm> DriftPpm::value() const noexcept { return value_; }

// uses-cert: stamp GOLD 868B-567E-39E1-CE1D
DriftPpm::DriftPpm(core::Deviation<core::ppm> value) noexcept : value_(value)
{
}

}  // namespace stream
