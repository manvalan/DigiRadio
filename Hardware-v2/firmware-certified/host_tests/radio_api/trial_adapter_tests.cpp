// uses-cert: stamp-file GOLD 1E12-BC8C-D09A-7B4E
/// @file
/// Host tests of the trial port over the queue of the radio task.

#include <cstdint>
#include <variant>

#include <gtest/gtest.h>

#include "fake_radio_command_queue.hpp"
#include "fake_radio_time.hpp"
#include "radio_api/trial_control_adapter.hpp"
#include "trial_test_constants.hpp"

namespace {

/// The adapter over a scripted queue.
// uses-cert: stamp GOLD 0050-75F3-50F6-F1B0
struct AdapterRig {
    /// The queue the adapter submits to.
    radio_api_test::FakeRadioCommandQueue queue;
    /// The clock of the deadlines.
    radio_test::FakeRadioTime time;
    /// The unit under test.
    radio_api::TrialControlAdapter adapter{queue, time};
};

/// An answer of the radio with this property answer, chip in FM.
// uses-cert: stamp GOLD 9775-6BC9-4B81-32C0
radio_api_test::Submitted answerOf(radio::ChipAnswer answer,
                                   radio::RadioStatus outcome)
{
    radio::CommandStatus status{outcome, {}};
    status.health.chip.band = radio::Band::Fm;
    status.property = answer;
    return status;
}

/// An answer of a command that worked, with this property answer.
// uses-cert: stamp GOLD 654B-F830-32E5-759B
radio_api_test::Submitted answerOf(radio::ChipAnswer answer)
{
    return answerOf(answer, radio::RadioStatus{});
}

}  // namespace

/// A protected address is refused without a command to the radio.
// uses-cert: stamp GOLD CBF0-CF85-D8D9-0F8C
TEST(TrialAdapter, ProtectedWriteNeverReachesTheRadio)
{
    AdapterRig rig;
    const auto written = rig.adapter.write(
        {trial_test::kProtected.front(), trial_test::kWord});
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(std::get<api::TrialRefusal>(written.error()),
              api::TrialRefusal::Protected);
    EXPECT_TRUE(rig.queue.commands.empty());
}

/// A write the radio took is in the state, with its band.
// uses-cert: stamp GOLD 764C-0B63-959E-478F
TEST(TrialAdapter, WriteIsShownInTheState)
{
    AdapterRig rig;
    rig.queue.answers.push_back(answerOf(trial_test::kWord));
    const auto written =
        rig.adapter.write({trial_test::kFreeAddress, trial_test::kWord});
    ASSERT_TRUE(written.has_value());
    EXPECT_EQ(written->band, api::TunerBand::Fm);
    const api::TrialState state = rig.adapter.state();
    ASSERT_EQ(state.fm.count, 1U);
    EXPECT_EQ(state.fm.items.front().address, trial_test::kFreeAddress);
    EXPECT_EQ(state.fm.items.front().value, trial_test::kWord);
    EXPECT_EQ(state.dab.count, 0U);
}

/// A full band is a refusal of the trial; factory empties the state.
// uses-cert: stamp GOLD 7EB6-7B45-DABA-5A3B
TEST(TrialAdapter, FullBandAndFactory)
{
    AdapterRig rig;
    rig.queue.answers.push_back(answerOf(trial_test::kWord));
    ASSERT_TRUE(
        rig.adapter.write({trial_test::kFreeAddress, trial_test::kWord}));
    rig.queue.answers.push_back(
        answerOf(std::unexpected(radio::TrialError::Full),
                 std::unexpected(radio::RadioError::BadArgument)));
    const auto full =
        rig.adapter.write({trial_test::kOtherAddress, trial_test::kWord});
    ASSERT_FALSE(full.has_value());
    EXPECT_EQ(std::get<api::TrialRefusal>(full.error()),
              api::TrialRefusal::Full);
    ASSERT_TRUE(rig.adapter.factory().has_value());
    EXPECT_EQ(rig.adapter.state().fm.count, 0U);
}

/// A refusal of the chip reaches the caller as a failure of the radio.
// uses-cert: stamp GOLD 4B2C-8A24-5C38-BAAB
TEST(TrialAdapter, ChipRefusalIsAPortFailure)
{
    AdapterRig rig;
    radio::CommandStatus refused{
        std::unexpected(radio::RadioError::CommandRejected), {}};
    rig.queue.answers.push_back(refused);
    const auto written =
        rig.adapter.write({trial_test::kFreeAddress, trial_test::kWord});
    ASSERT_FALSE(written.has_value());
    EXPECT_TRUE(std::holds_alternative<api::PortFailure>(written.error()));
    EXPECT_EQ(rig.adapter.state().fm.count, 0U);
}

/// A read gives the word of the chip.
// uses-cert: stamp GOLD 127B-2750-A1E6-8078
TEST(TrialAdapter, ReadGivesTheWord)
{
    AdapterRig rig;
    rig.queue.answers.push_back(answerOf(trial_test::kWord));
    const auto read = rig.adapter.read(trial_test::kFreeAddress);
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->value, trial_test::kWord);
}

/// TEST_GET_RSSI gives the signed value of the chip.
// uses-cert: stamp GOLD FBF1-7130-E713-F3F6
TEST(TrialAdapter, TestRssiIsSigned)
{
    AdapterRig rig;
    const std::uint16_t bits = trial_test::kNegativeRssiBits;
    rig.queue.answers.push_back(answerOf(bits));
    const auto rssi = rig.adapter.testRssi();
    ASSERT_TRUE(rssi.has_value());
    EXPECT_EQ(*rssi, trial_test::kNegativeRssiQ8);
}
