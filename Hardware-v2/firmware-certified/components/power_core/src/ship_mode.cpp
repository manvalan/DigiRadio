// uses-cert: stamp-file GOLD E98A-89AB-C123-503F
/// @file
/// The stored bytes of a shutdown trace.

#include "power/ship_mode.hpp"

#include <algorithm>
#include <utility>

#include "core/constants.hpp"

namespace power {

namespace {

/// Where each part of a trace is stored.
enum class TraceByte : std::uint8_t {
    Reason,
    Step,
    State,
    Before,
    After,
    Vbus,
    SecondsLow,
    SecondsHigh,
    Count,
};

static_assert(std::to_underlying(TraceByte::Count) == kShutdownTraceBytes,
              "one byte for each part of the trace");

/// The stored byte at this place.
// uses-cert: stamp GOLD E19C-6E15-E9B4-B984
std::uint8_t& at(ShutdownTraceBlob& blob, TraceByte place) noexcept
{
    return blob[std::to_underlying(place)];
}

/// The stored byte at this place, read only.
// uses-cert: stamp GOLD 3845-9CEB-EE0D-3A21
std::uint8_t at(const ShutdownTraceBlob& blob, TraceByte place) noexcept
{
    return blob[std::to_underlying(place)];
}

/// The value of an enum stored at this place, when Last or below.
template <typename Value>
// uses-cert: stamp GOLD A063-8EE9-2069-240D
std::optional<Value> enumAt(const ShutdownTraceBlob& blob, TraceByte place,
                            Value last) noexcept
{
    const std::uint8_t raw = at(blob, place);
    if (raw > std::to_underlying(last)) {
        return std::nullopt;
    }
    return static_cast<Value>(raw);
}

/// The seconds a trace can hold.
// uses-cert: stamp GOLD C8DC-1B95-BAD0-C310
std::uint16_t storedSeconds(core::Delay<core::s> since) noexcept
{
    const core::s::Rep largest = kTraceSecondsMax;
    const core::s::Rep count = std::clamp(since.value(), core::s::Rep{0},
                                          largest);
    return static_cast<std::uint16_t>(count);
}

}  // namespace

// uses-cert: stamp GOLD 09F7-0629-B339-1811
ShutdownTraceBlob encodeTrace(const ShutdownTrace& trace) noexcept
{
    ShutdownTraceBlob blob{};
    at(blob, TraceByte::Reason) = std::to_underlying(trace.reason);
    at(blob, TraceByte::Step) = std::to_underlying(trace.step);
    at(blob, TraceByte::State) = std::to_underlying(trace.state);
    at(blob, TraceByte::Before) = trace.before.value();
    at(blob, TraceByte::After) = trace.after.value();
    at(blob, TraceByte::Vbus) = std::to_underlying(trace.vbus);
    const std::uint16_t seconds = storedSeconds(trace.sinceBoot);
    at(blob, TraceByte::SecondsLow) = static_cast<std::uint8_t>(seconds);
    at(blob, TraceByte::SecondsHigh) =
        static_cast<std::uint8_t>(seconds >> core::kByteBits);
    return blob;
}

// uses-cert: stamp GOLD 82FC-FD33-B3E6-7FBC
std::optional<ShutdownTrace> decodeTrace(
    const ShutdownTraceBlob& blob) noexcept
{
    const auto reason = enumAt(blob, TraceByte::Reason, ShipReason::Storage);
    const auto step = enumAt(blob, TraceByte::Step, ShipStep::Cancel);
    const auto state = enumAt(blob, TraceByte::State, ShipState::Cancelled);
    const auto vbus = enumAt(blob, TraceByte::Vbus, VbusPresence::Present);
    if (!reason || !step || !state || !vbus) {
        return std::nullopt;
    }
    const auto high = static_cast<unsigned>(at(blob, TraceByte::SecondsHigh));
    const unsigned seconds = at(blob, TraceByte::SecondsLow) |
        (high << core::kByteBits);
    return ShutdownTrace{*reason, *step, *state,
                         ShipBits{at(blob, TraceByte::Before)},
                         ShipBits{at(blob, TraceByte::After)}, *vbus,
                         core::Delay<core::s>{seconds}};
}

}  // namespace power
