// uses-cert: stamp-file GOLD 52B7-8765-F4BE-3FBD
/// @file
/// Host tests of the FM receiver: the tuner and the RDS together.

#include <gtest/gtest.h>

#include "fm_test_constants.hpp"
#include "fm_test_values.hpp"
#include "radio/fm_receiver.hpp"
#include "service_fakes.hpp"
#include "tuner_rig.hpp"
#include "tuner_test_constants.hpp"

namespace {

/// A receiver over a chip that runs FM.
// uses-cert: stamp GOLD AB8E-06C6-C882-7674
struct Rig {
    radio_test::TunerRig chip{radio::BootState::booted(radio::Band::Fm)};
    radio::FmReceiver receiver{chip.transport, chip.boot, chip.stc,
                               chip.time};
};

}  // namespace

/// Tune and measure are those of the tuner.
// uses-cert: stamp GOLD D075-CEC3-12F8-97B1
TEST(FmReceiver, TunesAsTheTuner)
{
    Rig rig;
    rig.chip.spi.addReply(radio_test::kStcPending, 2);
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kStcDone);
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kRsqReply);
    const auto channel = *radio_test::fmAt(radio_test::kMidKhz);
    ASSERT_TRUE(rig.receiver.tune(channel).has_value());
    ASSERT_TRUE(rig.receiver.signal().has_value());
    EXPECT_FALSE(rig.receiver.programme().name.has_value());
}
