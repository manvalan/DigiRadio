// uses-cert: stamp-file GOLD B5ED-F133-B09E-3D32
/// @file
/// The clock of the board as the services ask it.
#include <gtest/gtest.h>

#include "compose/monotonic_millis_clock.hpp"
#include "services_compose/compose_test_constants.hpp"

namespace {

/// A clock of the board that shows what the test sets.
// uses-cert: stamp GOLD 0C30-6F4F-B2FF-FF06
class SetClock final : public core::IMonotonicClock {
public:
    core::Instant<core::ms> shown{compose_test::kAtBoot};

    // uses-cert: stamp GOLD F5CF-B9FC-5F51-6B79
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return shown;
    }
};

// NOLINTNEXTLINE
// uses-cert: stamp GOLD C436-2443-8B73-9B8E
TEST(MonotonicMillisClock, TellsTheTimeOfTheBoardAtEachRead)
{
    SetClock board;
    const compose::MonotonicMillisClock clock(board);

    EXPECT_EQ(clock.now(), core::Instant<core::ms>{compose_test::kAtBoot});
    board.shown = core::Instant<core::ms>{compose_test::kChoiceAt};
    EXPECT_EQ(clock.now(), board.shown);
}

}  // namespace
