// uses-cert: stamp-file GOLD 6648-D18C-43E2-CF2F
/// @file
/// Host tests of the loads as the views of the board tell them.

#include <gtest/gtest.h>

#include "electrical_samples.hpp"
#include "power/board_loads.hpp"

namespace {

/// An analog view that is what the test sets.
// uses-cert: stamp GOLD 6019-D8C7-4230-DA61
class SettableAnalog final : public boot::IAnalogView {
public:
    /// The answer of analogOn().
    bool on{false};

    /// The set answer.
    // uses-cert: stamp GOLD D1F2-E08E-3C2B-5FBD
    [[nodiscard]] bool analogOn() const override { return on; }

    /// Always the first epoch.
    // uses-cert: stamp GOLD E2D0-35C4-5D52-C435
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return core::PowerEpoch::first();
    }
};

/// A listening view that answers Idle from a minute on, Off before.
// uses-cert: stamp GOLD 75D9-620A-2012-06BD
class IdleListening final : public power::IListeningView {
public:
    /// Idle or Off by the instant asked, with nothing counting.
    // uses-cert: stamp GOLD 2335-A697-9818-1154
    [[nodiscard]] power::ListeningView view(
        core::Instant<core::ms> now) const override
    {
        const bool later =
            now.fromOrigin().value() >= power_test::kMinuteMs;
        return {later ? power::ListeningState::Idle
                      : power::ListeningState::Off,
                std::nullopt, power::OffCause::None};
    }
};

}  // namespace

// uses-cert: stamp GOLD 0950-5573-A087-9E77
TEST(BoardLoads, TellsTheAnalogDomainAndTheListeningOfNow)
{
    SettableAnalog analog;
    IdleListening listening;
    power_test::SettableClock clock;
    clock.ms = power_test::kMinuteMs;
    const power::BoardLoads loads{{analog, listening, clock}};
    EXPECT_EQ(loads.loads().analog, power::AnalogState::Off);
    analog.on = true;
    EXPECT_EQ(loads.loads().analog, power::AnalogState::On);
    EXPECT_EQ(loads.loads().listening, power::ListeningState::Idle);
}
