// uses-cert: stamp-file GOLD C9E7-FE53-AEAD-1FFA
/// @file
/// Host tests of the injection of DAB_TUNE_FREQ: Automatic in the release,
/// chosen by the trial image.

#include <algorithm>

#include <gtest/gtest.h>

#include "dab_test_constants.hpp"
#include "radio/dab_command.hpp"
#include "radio/dab_tuner.hpp"
#include "radio/trial_injection.hpp"
#include "tuner_rig.hpp"
#include "tuner_test_constants.hpp"

namespace {

/// A DAB tuner that asks a trial for the injection.
// uses-cert: stamp GOLD 3E23-6A50-B0FA-954E
struct InjectionRig {
    /// Chip, transport and boot state of a chip that runs DAB.
    radio_test::TunerRig chip{radio::BootState::booted(radio::Band::Dab)};
    /// The injection the test chooses.
    radio::TrialInjection injection;
    /// The unit under test.
    radio::DabTuner tuner{chip.transport, chip.boot, chip.stc, &injection};
};

/// The last channel of the plan.
const radio::DabChannel kFinal =
    *radio::DabChannel::fromIndex(radio_test::kLastIndex);

/// DAB_TUNE_FREQ of the last channel with this injection.
// uses-cert: stamp GOLD C1CA-EC4F-7F2D-D200
radio::SiCommand tuneFinal(radio::TuneInjection injection)
{
    return radio::dabTuneFreq(
        kFinal, radio::AntennaCapacitor::automatic(), injection);
}

/// The DAB_TUNE_FREQ the rig wrote when it began a tune.
// uses-cert: stamp GOLD D8D7-34BA-5390-D62F
radio_test::Bytes tuneWritten(InjectionRig& rig)
{
    rig.chip.spi.addReply(radio_test::kStcPending, 2);
    EXPECT_TRUE(rig.tuner.beginTune(kFinal).has_value());
    return rig.chip.writes().at(1);
}

}  // namespace

/// Without an injection the command is the release one.
// uses-cert: stamp GOLD DF25-3421-6699-A5A1
TEST(TuneInjection, AutomaticIsTheReleaseCommand)
{
    EXPECT_TRUE(std::ranges::equal(
        tuneFinal(radio::TuneInjection::Automatic).bytes(),
        radio_test::kTuneLastBytes));
    EXPECT_EQ(radio::injectionOf(nullptr), radio::TuneInjection::Automatic);
}

/// Low side injection sets ARG1 to 1.
// uses-cert: stamp GOLD 63EC-8319-A865-1996
TEST(TuneInjection, LowSideInArg1)
{
    EXPECT_TRUE(std::ranges::equal(
        tuneFinal(radio::TuneInjection::Low).bytes(),
        radio_test::kTuneLastLowBytes));
}

/// A new trial starts Automatic, so the tuner sends the release bytes.
// uses-cert: stamp GOLD FE5F-7717-2512-1CBC
TEST(TuneInjection, TrialStartsAutomatic)
{
    InjectionRig rig;
    EXPECT_EQ(tuneWritten(rig),
              radio_test::bytesOf(radio_test::kTuneLastBytes));
}

/// The tuner sends the injection the trial chose.
// uses-cert: stamp GOLD DF49-DE94-1E02-F5A5
TEST(TuneInjection, TunerSendsTheTrialChoice)
{
    InjectionRig rig;
    rig.injection.choose(radio::TuneInjection::High);
    EXPECT_EQ(tuneWritten(rig),
              radio_test::bytesOf(radio_test::kTuneLastHighBytes));
}
