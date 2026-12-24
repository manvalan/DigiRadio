// uses-cert: stamp-file GOLD A680-06CE-C221-EB58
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
// uses-cert: stamp GOLD FEEC-D55F-7C2C-2B02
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
// uses-cert: stamp GOLD 79EF-A48A-7556-58D3
std::optional<A2dpCodec> codecOf(std::string_view text) noexcept
{
    const auto number = btNumber(text);
    if (!number || *number < kA2dpEncoderFirst ||
        *number > kA2dpEncoderLast) {
        return std::nullopt;
    }
    return static_cast<A2dpCodec>(*number);
}

/// Keeps the value a line told; a value that is not valid is dropped and
/// counted, and the last valid one stays.
template <typename Value>
// uses-cert: stamp GOLD 7406-5E17-2BA7-DAD5
void keepValid(const std::optional<Value>& told, std::optional<Value>& kept,
               std::uint16_t& discarded) noexcept
{
    if (told) {
        kept = told;
    } else if (discarded < kBtDiscardedLinesMax) {
        ++discarded;
    }
}

/// Takes one +KEY=text line of the format; other keys change nothing.
// uses-cert: stamp GOLD D911-B0D5-0A16-0932
void takeValue(const BtEvent& event, boot::BtStreamReport& report) noexcept
{
    BtStreamFormat& format = report.format;
    if (event.key == kKeyI2sRate) {
        keepValid(rateOf(event.text), format.i2s, report.discarded);
    } else if (event.key == kKeyA2dpRate) {
        keepValid(rateOf(event.text), format.a2dp, report.discarded);
    } else if (event.key == kKeyA2dpEncoder) {
        keepValid(codecOf(event.text), format.codec, report.discarded);
    }
}

}  // namespace

// uses-cert: stamp GOLD 30E7-F02C-74FB-7F8E
void BtStreamRecord::onEvent(const BtEvent& event) noexcept
{
    if (event.kind == BtEventKind::Value) {
        takeValue(event, report_);
    } else if (event.kind == BtEventKind::A2dpStatus &&
               event.number == kA2dpStatusSettled &&
               clock_ == DspClock::Absent) {
        report_.early = boot::BtEarlyStream::Seen;
    }
}

// uses-cert: stamp GOLD 769C-B681-2298-4D3F
void BtStreamRecord::seeDspClock(DspClock clock) noexcept { clock_ = clock; }

// uses-cert: stamp GOLD 3D42-CBE0-8EE7-89A2
void BtStreamRecord::forgetModule() noexcept { report_ = {}; }

// uses-cert: stamp GOLD 0DDA-3B21-82A1-5FCA
void BtStreamRecord::forgetFormat() noexcept { report_.format = {}; }

// uses-cert: stamp GOLD 8EE7-44F2-F508-DEB1
const boot::BtStreamReport& BtStreamRecord::report() const noexcept
{
    return report_;
}

}  // namespace bt1058
