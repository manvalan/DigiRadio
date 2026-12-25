// uses-cert: stamp-file GOLD 7ABA-17BB-1625-49E1
/// @file
/// The busy flash that the consumers of the update state read.

#include <gtest/gtest.h>

#include "recovery_shell/flash_busy_state.hpp"

namespace {

/// An update state that the test sets.
// uses-cert: stamp GOLD 9063-E737-C98E-E8C2
class UpdateFlag final : public boot::IOtaState {
public:
    bool running = false;

    // uses-cert: stamp GOLD 914A-FE58-0508-28A7
    bool inProgress() const override { return running; }
};

}  // namespace

// uses-cert: stamp GOLD E407-352C-A375-4E76
TEST(FlashBusyState, FollowsTheUpdate)
{
    UpdateFlag update;
    const recovery_shell::FlashBusyState busy{update};
    EXPECT_FALSE(busy.inProgress());
    update.running = true;
    EXPECT_TRUE(busy.inProgress());
    update.running = false;
    EXPECT_FALSE(busy.inProgress());
}
