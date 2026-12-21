// uses-cert: stamp-file GOLD 51D2-4371-7D09-78B2
/// @file
/// Host tests of the wait for the clear-to-send flag of the Si4684.

#include <algorithm>

#include <gtest/gtest.h>

#include "fake_radio_spi.hpp"
#include "radio/cts_waiter.hpp"
#include "radio_test_constants.hpp"
#include "transport_test_constants.hpp"

namespace {

/// A waiter without INTB over a fake chip and a fake clock.
// uses-cert: stamp GOLD 0D5F-A98C-5DE0-E1C0
struct Rig {
    radio_test::FakeRadioTime time;
    radio_test::FakeRadioSpi spi{time};
    radio::CtsWaiter waiter{spi, time, time, nullptr};
};

}  // namespace

/// A chip ready at once costs one read of lead-in and status, all zeros out.
// uses-cert: stamp GOLD 3D9E-872D-C9C8-8F6F
TEST(CtsWaiter, ReadyAtFirstPoll)
{
    Rig rig;
    rig.spi.addReply(radio_test::kReadyReply);
    EXPECT_TRUE(rig.waiter.wait(radio::kCtsTimeoutMs).has_value());
    ASSERT_EQ(rig.spi.transfers().size(), 1);
    EXPECT_TRUE(std::ranges::equal(rig.spi.transfers()[0].out,
                                   radio_test::kPollBytes));
    EXPECT_EQ(rig.spi.transfers()[0].wanted, radio_test::kPollLength);
}
