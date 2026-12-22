// uses-cert: stamp-file GOLD 339B-D374-9B63-39EC
/// @file
/// Tests of the update state seen by the bridge.

#include <gtest/gtest.h>

#include "dsp_ports/ota_update_activity.hpp"

namespace dsp_ports {
namespace {

/// An update state a test sets.
// uses-cert: stamp GOLD 5EA4-D3EA-E953-DC05
class FakeOtaState final : public boot::IOtaState {
public:
    // uses-cert: stamp GOLD 9D75-E5BB-36C9-FB1D
    [[nodiscard]] bool inProgress() const override { return running; }

    bool running = false;
};

// uses-cert: stamp GOLD 5F3E-628A-9DB6-277B
TEST(OtaUpdateActivity, FollowsTheUpdateState)
{
    FakeOtaState ota;
    const OtaUpdateActivity activity{ota};
    EXPECT_FALSE(activity.inProgress());
    ota.running = true;
    EXPECT_TRUE(activity.inProgress());
}

}  // namespace
}  // namespace dsp_ports
