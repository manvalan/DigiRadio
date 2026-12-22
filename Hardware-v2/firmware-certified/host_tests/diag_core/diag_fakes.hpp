// uses-cert: stamp-file GOLD 3094-4F2A-0834-036D
/// @file
/// Fakes shared by the host tests of the peripheral checks.
#pragma once

#include <array>
#include <optional>
#include <string_view>

#include "core/monotonic_clock.hpp"
#include "diag/diag_check.hpp"
#include "diag/diag_checks.hpp"
#include "diag/diag_registry.hpp"
#include "diag/expected_checks.hpp"

namespace diag_test {

/// A clock that the test sets.
// uses-cert: stamp GOLD CC6B-094E-C957-0A07
class FakeClock final : public core::IMonotonicClock {
public:
    /// Uptime the next read returns.
    std::uint32_t uptime = 0;

    /// The uptime the test chose.
    // uses-cert: stamp GOLD 2CD0-C83E-DA63-3A10
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{uptime}};
    }
};

/// Position of the check of U7, the informative one, in the expected list.
inline constexpr auto kU7At =
    static_cast<std::size_t>(diag::PeripheralCheck::FlashU7);

/// Every check expected, as with a battery declared.
// uses-cert: stamp GOLD 5B28-59D9-FEC1-DF93
inline diag::ExpectedChecks allExpected() noexcept
{
    return diag::expectedChecks(power::BatteryFitted::Yes);
}

/// The reads a fake check has served.
// uses-cert: stamp GOLD 7452-D45D-28BB-3601
struct ReadCount {
    /// Number of reads so far.
    int reads = 0;

    /// Counts one read.
    // uses-cert: stamp GOLD 2E87-B899-4CE3-C587
    void noteRead() noexcept { ++reads; }
};

/// A check whose reading the test changes, and that counts its reads.
// uses-cert: stamp GOLD 33FF-5214-50C2-F9A1
class FakeCheck final : public diag::IDiagCheck {
public:
    /// What the next read returns.
    diag::Outcome outcome = diag::Outcome::Passed;
    /// Words the next read returns.
    std::string_view detail = "ok";
    /// Instant the next read claims for its reading.
    std::optional<std::uint32_t> takenAtMs = 0;
    /// The reads served; the query is noted too.
    mutable ReadCount count;

    /// The reading the test chose.
    // uses-cert: stamp GOLD 187E-B84C-96F3-88E9
    [[nodiscard]] diag::Reading read() const override
    {
        count.noteRead();
        return diag::makeReading(outcome, detail, takenAtMs);
    }
};

/// One passing check for every expected peripheral, and their registry.
// uses-cert: stamp GOLD 3EDA-F2CC-FD76-7FB9
struct FilledRegistry {
    /// Registers every check but the one at the skipped position.
    // uses-cert: stamp GOLD 8BBE-5ACA-1597-43A1
    explicit FilledRegistry(
        std::size_t skipped = diag::kPeripheralCheckCount,
        power::BatteryFitted battery = power::BatteryFitted::Yes)
        : registry{clock, diag::expectedChecks(battery)}
    {
        for (std::size_t at = 0; at < checks.size(); ++at) {
            if (at != skipped) {
                static_cast<void>(
                    registry.add(diag::kExpectedChecks[at], checks[at]));
            }
        }
    }

    /// The checks, in the order of the expected list.
    std::array<FakeCheck, diag::kPeripheralCheckCount> checks{};
    /// The clock of the registry, at the instant of the readings.
    FakeClock clock;
    /// The registry they are registered in.
    diag::DiagRegistry registry;
};

}  // namespace diag_test
