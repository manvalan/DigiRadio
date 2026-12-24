// uses-cert: stamp-file GOLD 4D12-720C-401E-EC29
/// @file
/// The clock of the board as the services ask it.
#include <gtest/gtest.h>

#include "compose/monotonic_millis_clock.hpp"
#include "services_compose/compose_test_constants.hpp"

namespace {

/// A clock of the board that shows what the test sets.
// uses-cert: stamp GOLD 6223-F646-4B61-62A6
class SetClock final : public core::IMonotonicClock {
public:
    core::Instant<core::ms> shown{compose_test::kAtBoot};

    // uses-cert: stamp GOLD 52B6-4517-EF84-60B0
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return shown;
    }
};

// NOLINTNEXTLINE
// uses-cert: stamp GOLD 37DB-A88D-6FCF-A88A
TEST(MonotonicMillisClock, TellsTheTimeOfTheBoardAtEachRead)
{
    SetClock board;
    const compose::MonotonicMillisClock clock(board);

    EXPECT_EQ(clock.now(), core::Instant<core::ms>{compose_test::kAtBoot});
    board.shown = core::Instant<core::ms>{compose_test::kChoiceAt};
    EXPECT_EQ(clock.now(), board.shown);
}

}  // namespace
