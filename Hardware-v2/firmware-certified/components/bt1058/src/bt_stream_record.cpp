// uses-cert: stamp-file GOLD EEA9-63B0-6D49-1E35
/// @file
/// The stream as the BT1058 tells it.

#include "bt1058/bt_stream_record.hpp"

#include <cstdint>
#include <limits>
#include <utility>
#include <optional>
#include <string_view>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

namespace {

/// The rate a line tells; nothing when it is not a rate.
// uses-cert: stamp GOLD 850E-A375-1509-8C1D
std::optional<SampleRate> rateOf(std::string_view text) noexcept
{
    const auto number = btNumber(text);
    using Rep = SampleRate::Rep;
    if (!number || *number == 0 ||
        std::cmp_greater(*number, std::numeric_limits<Rep>::max())) {
        return std::nullopt;
    }
    return SampleRate{static_cast<Rep>(*number)};
}

/// The codec a line tells; nothing when the number is not a known one.
// uses-cert: stamp GOLD CD3F-6C73-C254-CABE
std::optional<A2dpCodec> codecOf(std::string_view text) noexcept
{
    const auto number = btNumber(text);
    if (!number || *number < kA2dpEncoderFirst ||
        *number > kA2dpEncoderLast) {
        return std::nullopt;
    }
    return static_cast<A2dpCodec>(*number);
}

/// Takes one +KEY=text line into the format; other keys leave it as it is.
// uses-cert: stamp GOLD 363D-BA54-04A0-0F34
void takeValue(const BtEvent& event, BtStreamFormat& format) noexcept
{
    if (event.key == kKeyI2sRate) {
        format.i2s = rateOf(event.text);
    } else if (event.key == kKeyA2dpRate) {
        format.a2dp = rateOf(event.text);
    } else if (event.key == kKeyA2dpEncoder) {
        format.codec = codecOf(event.text);
    }
}

}  // namespace

// uses-cert: stamp GOLD 798E-EAFB-5E7D-E661
void BtStreamRecord::onEvent(const BtEvent& event) noexcept
{
    if (event.kind == BtEventKind::Value) {
        takeValue(event, report_.format);
    } else if (event.kind == BtEventKind::A2dpStatus &&
               event.number == kA2dpStatusSettled &&
               clock_ == DspClock::Absent) {
        report_.early = boot::BtEarlyStream::Seen;
    }
}

// uses-cert: stamp GOLD 082D-FC2F-2C3B-98FA
void BtStreamRecord::seeDspClock(DspClock clock) noexcept { clock_ = clock; }

// uses-cert: stamp GOLD 2BE3-C8F9-FBC1-8B68
void BtStreamRecord::forgetModule() noexcept { report_ = {}; }

// uses-cert: stamp GOLD E45C-D5D6-8FB6-EDDD
const boot::BtStreamReport& BtStreamRecord::report() const noexcept
{
    return report_;
}

}  // namespace bt1058
