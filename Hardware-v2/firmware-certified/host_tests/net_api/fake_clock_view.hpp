// uses-cert: stamp-file GOLD 9730-7A3B-0309-647A
/// @file
/// A fake of the view of the time of the device.
#pragma once

#include <expected>
#include <optional>

#include "svc/clock_view.hpp"
#include "svc/rome_time.hpp"

namespace api_test {

/// A clock that knows the UTC time the test set, or none.
// uses-cert: stamp GOLD 4512-1297-16D1-290F
class FakeClockView final : public svc::IClockView {
public:
    /// The time known; nothing means not synchronized.
    std::optional<svc::UtcTime> known;
    /// State, source and age answered.
    svc::ClockStatus said{svc::ClockState::NotSynced, {}, {}};

    /// The time of Rome of the known instant.
    // uses-cert: stamp GOLD 5A2E-5665-C06D-AB42
    [[nodiscard]] std::expected<svc::LocalTime, svc::ClockError> now(
        core::Instant<core::ms> at) const override
    {
        return utc(at).transform(&svc::RomeTime::fromUtc);
    }

    /// The known instant.
    // uses-cert: stamp GOLD 8E3D-B59A-33BB-CEED
    [[nodiscard]] std::expected<svc::UtcTime, svc::ClockError> utc(
        core::Instant<core::ms> /*at*/) const override
    {
        if (!known) {
            return std::unexpected(svc::ClockError::NotSynced);
        }
        return *known;
    }

    /// The chosen status.
    // uses-cert: stamp GOLD 2259-43A8-C197-1A37
    [[nodiscard]] svc::ClockStatus status(
        core::Instant<core::ms> /*at*/) const override
    {
        return said;
    }
};

/// The instant of UTC a test wrote in seconds from 1970.
// uses-cert: stamp GOLD B497-6FAD-0783-3CE0
inline svc::UtcTime utcOf(std::int64_t seconds)
{
    return svc::UtcTime{core::Delay<core::s>{seconds}};
}

}  // namespace api_test
