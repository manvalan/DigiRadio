// uses-cert: stamp-file GOLD 3704-5867-0410-E08B
/// @file
/// Tests of the update state seen by the bridge.

#include <gtest/gtest.h>

#include "dsp_ports/ota_update_activity.hpp"

namespace dsp_ports {
namespace {

/// An update state a test sets.
// uses-cert: stamp GOLD D0F4-1066-FDDB-3656
class FakeOtaState final : public boot::IOtaState {
public:
    // uses-cert: stamp GOLD D869-2717-5599-EA52
    [[nodiscard]] bool inProgress() const override { return running; }

    bool running = false;
};

// uses-cert: stamp GOLD 9E65-9661-AD56-31AD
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
