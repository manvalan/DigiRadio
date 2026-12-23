// uses-cert: stamp-file GOLD 7AA4-C3C0-0A7B-C8FC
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
// uses-cert: stamp GOLD EA47-186A-57AC-0CEE
class FakeClock final : public core::IMonotonicClock {
public:
    /// Uptime the next read returns.
    std::uint64_t uptime = 0;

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
// uses-cert: stamp GOLD 038B-2BD3-0725-1197
inline diag::ExpectedChecks allExpected() noexcept
{
    return diag::expectedChecks(power::BatteryFitted::Yes,
                                diag::FilesystemPart::Composed);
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
// uses-cert: stamp GOLD 0C28-BC2A-9F5E-3FF1
struct FilledRegistry {
    /// Registers every check but the one at the skipped position.
    // uses-cert: stamp GOLD 582B-4257-ECB9-D9AE
    explicit FilledRegistry(
        std::size_t skipped = diag::kPeripheralCheckCount,
        power::BatteryFitted battery = power::BatteryFitted::Yes)
        : registry{clock, diag::expectedChecks(
                              battery, diag::FilesystemPart::Composed)}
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
