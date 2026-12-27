// uses-cert: stamp-file GOLD 5180-C4C3-3BB3-5583
/// @file
/// Host tests of the property desk and of the writes kept by the trial
/// image: both bands are forgotten together, each write is read back at its
/// own index, a chip that is not running takes nothing, and every command
/// answers for itself.

#include <cstdint>
#include <optional>

#include <gtest/gtest.h>

#include "radio/trial_overrides.hpp"
#include "trial_rig.hpp"
#include "trial_test_constants.hpp"

namespace {

using trial_test::TrialRig;

/// The free address of the tests, as the writes keep it.
// uses-cert: stamp GOLD 4331-36AE-F8E3-E00E
radio::PropertyAddress freeAddress()
{
    return radio::PropertyAddress::writable(trial_test::kFreeAddress)
        .value();
}

/// The other free address of the tests, as the writes keep it.
// uses-cert: stamp GOLD F7A6-07EC-DDF5-4172
radio::PropertyAddress otherAddress()
{
    return radio::PropertyAddress::writable(trial_test::kOtherAddress)
        .value();
}

/// The id of a property at this address.
// uses-cert: stamp GOLD 63D0-32CF-ED18-A785
radio::PropertyId idOf(radio::PropertyAddress address)
{
    return radio::RawProperties::of(address,
                                    radio::PropertyWord(trial_test::kWord))
        .id();
}

/// The read of the free address.
// uses-cert: stamp GOLD 73BA-0D60-2045-7A7A
radio::RadioCommand readFree()
{
    return radio::command::ChipProperty{radio::command::ReadProperty{
        radio::PropertyAddress::readable(trial_test::kFreeAddress)}};
}

}  // namespace

/// Forgetting the writes empties both bands, not only FM.
// uses-cert: stamp GOLD 971F-6AAE-0C45-2AC6
TEST(TrialOverrides, ClearForgetsBothBands)
{
    radio::TrialOverrides overrides;
    const radio::PropertyWord word(trial_test::kWord);
    overrides.adopt(radio::Band::Fm, freeAddress(), word);
    overrides.adopt(radio::Band::Dab, otherAddress(), word);
    overrides.clear();
    EXPECT_EQ(overrides.count(radio::Band::Fm), 0U);
    EXPECT_EQ(overrides.count(radio::Band::Dab), 0U);
}

/// Each kept write is read back at its own index.
// uses-cert: stamp GOLD 5E14-AEAE-1CFE-FBBE
TEST(TrialOverrides, AtReadsEachIndex)
{
    radio::TrialOverrides overrides;
    const radio::PropertyWord word(trial_test::kWord);
    overrides.adopt(radio::Band::Dab, freeAddress(), word);
    overrides.adopt(radio::Band::Dab, otherAddress(), word);
    EXPECT_EQ(overrides.at(radio::Band::Dab, 0).id(), idOf(freeAddress()));
    EXPECT_EQ(overrides.at(radio::Band::Dab, 1).id(),
              idOf(otherAddress()));
}

/// A boot that failed keeps its band, but the chip does not run: a write
/// is NotBooted and is not kept.
// uses-cert: stamp GOLD 2B05-C442-286C-8846
TEST(TrialDesk, FailedBootRefusesAWrite)
{
    TrialRig rig;
    rig.radio.bench.chip.script().mute = true;
    ASSERT_FALSE(rig.radio.service.handle(radio_test::tuneTo(
                                              radio::Band::Fm))
                     .outcome.has_value());
    rig.radio.bench.chip.script().mute = false;
    const radio::CommandStatus status = rig.write(trial_test::kWord);
    ASSERT_FALSE(status.outcome.has_value());
    EXPECT_EQ(status.outcome.error(), radio::RadioError::NotBooted);
    EXPECT_EQ(rig.overrides.count(radio::Band::Fm), 0U);
}

/// TEST_GET_RSSI answers the 8.8 bits the chip sent.
// uses-cert: stamp GOLD 7239-A394-0AD3-5BEF
TEST(TrialDesk, TestRssiAnswersTheBits)
{
    TrialRig rig;
    rig.tune(radio::Band::Dab);
    rig.radio.chip.replies().answerWith(trial_test::kTestGetRssiOp,
                                        trial_test::kNegativeRssiReply);
    const radio::CommandStatus status =
        rig.radio.service.handle(radio::command::ChipProperty{
            radio::command::ReadTestRssi{}});
    ASSERT_TRUE(status.outcome.has_value());
    EXPECT_EQ(status.property,
              radio::ChipAnswer(trial_test::kNegativeRssiBits));
}

/// A command that answers nothing does not repeat the answer before it.
// uses-cert: stamp GOLD 142A-F365-2F87-E533
TEST(TrialDesk, ForgetDoesNotRepeatTheLastAnswer)
{
    TrialRig rig;
    rig.tune(radio::Band::Fm);
    rig.radio.chip.replies().answerWith(trial_test::kGetPropertyOp,
                                        trial_test::kWordReply);
    ASSERT_TRUE(rig.radio.service.handle(readFree()).property.has_value());
    const radio::CommandStatus status =
        rig.radio.service.handle(radio::command::ChipProperty{
            radio::command::ForgetWrites{}});
    ASSERT_TRUE(status.outcome.has_value());
    EXPECT_EQ(status.property, std::nullopt);
}
