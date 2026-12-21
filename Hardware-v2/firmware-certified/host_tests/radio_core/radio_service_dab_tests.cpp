// uses-cert: stamp-file GOLD 35BC-F823-4897-6553
/// @file
/// Host tests of the DAB services and of the refresh of the radio service.

#include <gtest/gtest.h>

#include "service_rig.hpp"

namespace {

using radio_test::ServiceRig;

/// A service of the canned ensemble.
constexpr radio::DabServiceRef kService{radio_test::kServiceId,
                                        radio_test::kComponentId};

/// Tunes DAB and loads the list: the start of every service test.
// uses-cert: stamp GOLD 18CC-8BEF-79B5-5704
void prepare(ServiceRig& rig)
{
    const radio::RadioCommand tune = radio::command::TuneDab{
        *radio::DabChannel::fromIndex(radio_test::kLastIndex)};
    ASSERT_TRUE(rig.service.handle(tune).outcome.has_value());
    ASSERT_TRUE(rig.service.handle(radio::command::LoadServices{})
                    .outcome.has_value());
    rig.bench.journal.clear();
}

/// The command failed for this reason.
// uses-cert: stamp GOLD 856A-84D1-7305-6EBD
void expectError(const radio::CommandStatus& status, radio::RadioError error)
{
    ASSERT_FALSE(status.outcome.has_value());
    EXPECT_EQ(status.outcome.error(), error);
}

}  // namespace

/// The list read is what services() hands out.
// uses-cert: stamp GOLD AD9C-78B7-C75C-BB98
TEST(RadioServiceDab, LoadServicesKeepsTheList)
{
    ServiceRig rig;
    prepare(rig);
    const auto list = rig.service.services();
    ASSERT_TRUE(list.has_value());
    ASSERT_EQ(list->services().size(), 2);
    EXPECT_EQ(list->services()[0].name(), radio_test::kFirstLabel);
}

/// Without a loaded list no service starts and no byte goes out.
// uses-cert: stamp GOLD 9BBB-D012-8913-B2C7
TEST(RadioServiceDab, StartWithoutAListIsRefused)
{
    ServiceRig rig;
    const auto status =
        rig.service.handle(radio::command::StartService{kService});
    expectError(status, radio::RadioError::NotReady);
    EXPECT_EQ(status.health.lastError, radio::RadioError::NotReady);
    EXPECT_EQ(rig.chip.transfers(), 0);
}

/// Start, then stop what was started; a second stop has nothing to do.
// uses-cert: stamp GOLD AD0C-D37C-0443-AFA9
TEST(RadioServiceDab, StartThenStop)
{
    ServiceRig rig;
    prepare(rig);
    ASSERT_TRUE(rig.service.handle(radio::command::StartService{kService})
                    .outcome.has_value());
    ASSERT_TRUE(rig.service.handle(radio::command::StopService{})
                    .outcome.has_value());
    ASSERT_TRUE(rig.service.handle(radio::command::StopService{})
                    .outcome.has_value());
    const std::vector<std::uint32_t> expected = {radio_test::kSeenStart,
                                                 radio_test::kSeenStop};
    EXPECT_EQ(rig.opcodes(), expected);
}

/// A new tune forgets the list and what was playing.
// uses-cert: stamp GOLD EAED-5251-93C7-180A
TEST(RadioServiceDab, RetuningForgetsTheService)
{
    ServiceRig rig;
    prepare(rig);
    ASSERT_TRUE(rig.service.handle(radio::command::StartService{kService})
                    .outcome.has_value());
    prepare(rig);
    ASSERT_TRUE(rig.service.handle(radio::command::StopService{})
                    .outcome.has_value());
    EXPECT_TRUE(rig.opcodes().empty());
}

/// Losing the analog side drops the list.
// uses-cert: stamp GOLD 6560-F108-C0A6-C340
TEST(RadioServiceDab, AnalogDroppingDropsTheList)
{
    ServiceRig rig;
    prepare(rig);
    rig.seams.analog.on = false;
    const auto status =
        rig.service.handle(radio::command::StartService{kService});
    expectError(status, radio::RadioError::AnalogOff);
    EXPECT_FALSE(rig.service.services().has_value());
    EXPECT_FALSE(status.health.dab.has_value());
}
