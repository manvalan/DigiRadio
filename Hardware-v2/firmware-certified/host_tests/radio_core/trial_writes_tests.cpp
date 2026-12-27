// uses-cert: stamp-file GOLD FF13-8E04-1E20-237E
/// @file
/// Host tests of the property commands of the trial image on the radio
/// service: the chip's answer reaches the caller, and the writes it took
/// come back after the plan of their band at every boot.

#include <cstddef>
#include <cstdint>
#include <optional>

#include <gtest/gtest.h>

#include "band_tune.hpp"
#include "fake_property_register.hpp"
#include "radio/trial_constants.hpp"
#include "radio/trial_overrides.hpp"
#include "service_rig.hpp"
#include "trial_test_constants.hpp"

namespace {

/// The write of a word to a free address.
// uses-cert: stamp GOLD 08B8-9C22-E487-6200
radio::RadioCommand writeOf(std::uint16_t address, std::uint16_t word)
{
    return radio::command::ChipProperty{radio::command::WriteProperty{
        radio::PropertyAddress::writable(address).value(),
        radio::PropertyWord(word)}};
}

/// A radio service with the writes of the trial and a chip that keeps the
/// properties written to it.
// uses-cert: stamp GOLD 7808-3AC6-CB3B-D66F
struct TrialRig {
    /// Builds the service and hands the register to its chip.
    // uses-cert: stamp GOLD D615-3103-7C35-A114
    TrialRig() { radio.chip.replies().air().properties = &chip; }

    /// Tunes the band after forgetting the values written so far.
    // uses-cert: stamp GOLD 24FB-77F9-272F-7960
    void tune(radio::Band band) { radio_test::tuneAfresh(radio, chip, band); }

    /// Writes the free address with this word.
    // uses-cert: stamp GOLD C282-003E-410D-1B5A
    radio::CommandStatus write(std::uint16_t word)
    {
        return radio.service.handle(
            writeOf(trial_test::kFreeAddress, word));
    }

    /// The value of the free address written since the last tune.
    // uses-cert: stamp GOLD A194-E974-456E-59BB
    [[nodiscard]] std::optional<std::uint16_t> written() const
    {
        return chip.valueOf(trial_test::kFreeAddress);
    }

    /// The writes the trial keeps.
    radio::TrialOverrides overrides;
    /// The service and its fake chip.
    radio_test::ServiceRig radio{radio_test::StoreSetup::Good,
                                 radio::SourcePriority::InternalFirst,
                                 &overrides};
    /// What the chip holds.
    radio_test::FakePropertyRegister chip;
};

}  // namespace

/// A write in FM is in the chip, and again after FM, DAB and FM.
// uses-cert: stamp GOLD E885-AF1D-D35A-A8A9
TEST(TrialWrites, FmWriteComesBackAfterABandChange)
{
    TrialRig rig;
    rig.tune(radio::Band::Fm);
    const radio::CommandStatus status = rig.write(trial_test::kWord);
    ASSERT_TRUE(status.outcome.has_value());
    EXPECT_EQ(status.property, radio::ChipAnswer(trial_test::kWord));
    EXPECT_EQ(rig.written(), trial_test::kWord);
    rig.tune(radio::Band::Dab);
    EXPECT_EQ(rig.written(), std::nullopt);
    rig.tune(radio::Band::Fm);
    EXPECT_EQ(rig.written(), trial_test::kWord);
}

/// A write the chip refuses reaches the caller and is never sent again.
// uses-cert: stamp GOLD DAB4-F016-D4EC-9108
TEST(TrialWrites, RefusedWriteIsNotKept)
{
    TrialRig rig;
    rig.tune(radio::Band::Fm);
    rig.radio.chip.replies().answerWith(trial_test::kSetPropertyOp,
                                        trial_test::kRefusedReply);
    const radio::CommandStatus status = rig.write(trial_test::kWord);
    rig.radio.chip.replies().answerWith(trial_test::kSetPropertyOp,
                                        trial_test::kAcceptedReply);
    EXPECT_EQ(status.outcome.error(), radio::RadioError::CommandRejected);
    EXPECT_EQ(rig.overrides.count(radio::Band::Fm), 0U);
    rig.tune(radio::Band::Dab);
    rig.tune(radio::Band::Fm);
    EXPECT_EQ(rig.written(), std::nullopt);
}

/// After the writes are forgotten, the next boot of FM sends the plan only.
// uses-cert: stamp GOLD 236B-BBDB-A527-B25B
TEST(TrialWrites, ForgetGivesTheFactoryPlanBack)
{
    TrialRig rig;
    rig.tune(radio::Band::Fm);
    ASSERT_TRUE(rig.write(trial_test::kWord).outcome.has_value());
    ASSERT_TRUE(rig.radio.service
                    .handle(radio::command::ChipProperty{
                        radio::command::ForgetWrites{}})
                    .outcome.has_value());
    rig.tune(radio::Band::Dab);
    rig.tune(radio::Band::Fm);
    EXPECT_EQ(rig.written(), std::nullopt);
}

/// Without a running application nothing is written or kept.
// uses-cert: stamp GOLD 43AB-D4F0-9E86-1114
TEST(TrialWrites, NothingBootedIsNotBooted)
{
    TrialRig rig;
    const radio::CommandStatus status = rig.write(trial_test::kWord);
    EXPECT_EQ(status.outcome.error(), radio::RadioError::NotBooted);
    EXPECT_EQ(rig.overrides.count(radio::Band::Fm), 0U);
}

/// A band holds kTrialWritesPerBand addresses; one more is Full, but a
/// kept address can still change.
// uses-cert: stamp GOLD 7394-9A49-4329-307B
TEST(TrialWrites, FullBandRefusesANewAddress)
{
    TrialRig rig;
    rig.tune(radio::Band::Fm);
    for (std::size_t index = 0; index < radio::kTrialWritesPerBand;
         ++index) {
        const auto address = static_cast<std::uint16_t>(
            trial_test::kFillFrom + index);
        ASSERT_TRUE(rig.radio.service.handle(writeOf(address,
                                                     trial_test::kWord))
                        .outcome.has_value());
    }
    const radio::CommandStatus status = rig.write(trial_test::kWord);
    EXPECT_EQ(status.outcome.error(), radio::RadioError::BadArgument);
    EXPECT_EQ(status.property,
              radio::ChipAnswer(std::unexpected(radio::TrialError::Full)));
    EXPECT_TRUE(rig.radio.service.handle(writeOf(trial_test::kFillFrom,
                                                 trial_test::kOtherWord))
                    .outcome.has_value());
}

/// The release has no writes: every write is refused before the chip.
// uses-cert: stamp GOLD 0088-33F7-FEDF-D530
TEST(TrialWrites, ReleaseRefusesWrites)
{
    radio_test::ServiceRig radio;
    radio_test::FakePropertyRegister chip;
    radio.chip.replies().air().properties = &chip;
    ASSERT_TRUE(radio.service.handle(radio_test::tuneTo(radio::Band::Fm))
                    .outcome.has_value());
    const radio::CommandStatus status = radio.service.handle(
        writeOf(trial_test::kFreeAddress, trial_test::kWord));
    EXPECT_EQ(status.outcome.error(), radio::RadioError::BadArgument);
    EXPECT_EQ(chip.valueOf(trial_test::kFreeAddress), std::nullopt);
}

/// A read answers RESP4-5 of GET_PROPERTY; other commands answer nothing.
// uses-cert: stamp GOLD EF7A-A1D6-D887-EA43
TEST(TrialWrites, ReadAnswersTheWord)
{
    TrialRig rig;
    rig.tune(radio::Band::Fm);
    rig.radio.chip.replies().answerWith(trial_test::kGetPropertyOp,
                                        trial_test::kWordReply);
    const radio::CommandStatus status =
        rig.radio.service.handle(radio::command::ChipProperty{
            radio::command::ReadProperty{radio::PropertyAddress::readable(
                trial_test::kFreeAddress)}});
    ASSERT_TRUE(status.outcome.has_value());
    EXPECT_EQ(status.property, radio::ChipAnswer(trial_test::kWord));
    const radio::RadioCommand tune = radio_test::tuneTo(radio::Band::Fm);
    EXPECT_EQ(rig.radio.service.handle(tune).property, std::nullopt);
}
