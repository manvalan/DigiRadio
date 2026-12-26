// uses-cert: stamp-file GOLD 939C-97D7-E18E-682F
/// @file
/// Every combination of the pieces of the network start that can fail, over
/// the real stack, starter, BLE service and link: a confirmed image never
/// restarts nor leaves, the BLE runs when the event loop exists, and health
/// says what failed.

#include <cstddef>
#include <string>
#include <tuple>

#include <gtest/gtest.h>

#include "../instant_at.hpp"
#include "stack_down_table_fixture.hpp"

namespace {

using ble_maint::BleState;
using boot::EventLoopStatus;
using boot::NetworkStackStatus;
using table_test::Piece;
using table_test::StackDownTableTest;
using testing::Values;

/// Whether every piece the status needs works.
// uses-cert: stamp GOLD E3B9-96EB-820E-1162
bool stackWorks(const table_test::Faults& faults)
{
    return faults.netif == Piece::Works && faults.loop == Piece::Works;
}

}  // namespace

/// Half an hour with the pieces of the row failing.
// uses-cert: stamp GOLD E2AE-C7D6-21DC-1919
TEST_P(StackDownTableTest, NeverRestartsAndTheBleFollowsTheEventLoop)
{
    boot();
    runHalfAnHour();

    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
    EXPECT_EQ(guarding_.history.abnormalCount().value(), 0U);
    const bool loop = faults_.loop == Piece::Works;
    EXPECT_EQ(service_.state() == BleState::Running, loop);
    EXPECT_EQ(service_.state() == BleState::NoEventLoop, !loop);
    EXPECT_EQ(ble_.seam.log.countOf("startBle") > 0, loop);
}

/// What health says of the row.
// uses-cert: stamp GOLD 9DF1-6FBA-FF8F-974D
TEST_P(StackDownTableTest, HealthSaysWhatFailed)
{
    boot();
    runHalfAnHour();

    const bool served = stackWorks(faults_) && faults_.http == Piece::Works;
    EXPECT_EQ(network_.stackStatus.get(),
              served ? NetworkStackStatus::Started
                     : NetworkStackStatus::Retrying);
    EXPECT_EQ(network_.stackStatus.eventLoop(),
              faults_.loop == Piece::Works ? EventLoopStatus::Ready
                                            : EventLoopStatus::Failed);
    EXPECT_EQ(wifiTaskRuns(),
              stackWorks(faults_) && faults_.wifiTask == Piece::Works);
}

INSTANTIATE_TEST_SUITE_P(
    EveryCombination, StackDownTableTest,
    testing::Combine(Values(Piece::Works, Piece::Fails),
                     Values(Piece::Works, Piece::Fails),
                     Values(Piece::Works, Piece::Fails),
                     Values(Piece::Works, Piece::Fails)));
