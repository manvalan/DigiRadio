// uses-cert: stamp-file GOLD 2A1A-5071-6E68-44CA
/// @file
/// A fake of the view of the time of the device.
#pragma once

#include <expected>
#include <optional>

#include "svc/clock_view.hpp"
#include "svc/rome_time.hpp"

namespace api_test {

/// A clock that knows the UTC time the test set, or none.
// uses-cert: stamp GOLD 727A-0A43-D6DC-5225
class FakeClockView final : public svc::IClockView {
public:
    /// The time known; nothing means not synchronized.
    std::optional<svc::UtcTime> known;
    /// State, source and age answered.
    svc::ClockStatus said{svc::ClockState::NotSynced, {}, {}};

    /// The time of Rome of the known instant.
    // uses-cert: stamp GOLD 6861-74C8-6907-FB69
    [[nodiscard]] std::expected<svc::LocalTime, svc::ClockError> now(
        core::Instant<core::ms> at) const override
    {
        return utc(at).transform(&svc::RomeTime::fromUtc);
    }

    /// The known instant.
    // uses-cert: stamp GOLD CADD-0330-D193-254D
    [[nodiscard]] std::expected<svc::UtcTime, svc::ClockError> utc(
        core::Instant<core::ms> /*at*/) const override
    {
        if (!known) {
            return std::unexpected(svc::ClockError::NotSynced);
        }
        return *known;
    }

    /// The chosen status.
    // uses-cert: stamp GOLD 6138-9E84-3BDC-0508
    [[nodiscard]] svc::ClockStatus status(
        core::Instant<core::ms> /*at*/) const override
    {
        return said;
    }
};

/// The instant of UTC a test wrote in seconds from 1970.
// uses-cert: stamp GOLD BFD0-941A-A2DE-410C
inline svc::UtcTime utcOf(std::int64_t seconds)
{
    return svc::UtcTime{core::Delay<core::s>{seconds}};
}

}  // namespace api_test
