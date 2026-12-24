// uses-cert: stamp-file GOLD 8D9D-57E8-C1F1-3E49
/// @file
/// Host tests of the network stack start: order, idempotence and failures.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/network_stack.hpp"

namespace {

/// Seam that records the calls and answers with the codes it is given.
// uses-cert: stamp GOLD 5D6E-13EA-4BD1-1AE0
class FakeNetifApi final : public boot_shell::IEspNetifApi {
public:
    /// Records the call and answers with the netif code.
    // uses-cert: stamp GOLD 4501-1491-8986-F5C2
    boot_shell::EspResult<void> initNetif() override
    {
        calls.emplace_back("netif");
        return answer(netifCode);
    }

    /// Records the call and answers with the loop code.
    // uses-cert: stamp GOLD 4873-DD9F-2C86-EC30
    boot_shell::EspResult<void> createEventLoop() override
    {
        calls.emplace_back("loop");
        return answer(loopCode);
    }

    std::vector<std::string> calls;
    boot_shell::EspCode netifCode = boot_shell::kEspOk;
    boot_shell::EspCode loopCode = boot_shell::kEspOk;

private:
    /// The result that matches the code.
    // uses-cert: stamp GOLD 69AB-13AB-9849-9AC3
    static boot_shell::EspResult<void> answer(boot_shell::EspCode code)
    {
        using Result = boot_shell::EspResult<void>;
        return code == boot_shell::kEspOk ? Result{}
                                          : Result{std::unexpected(code)};
    }
};

/// The netif comes before the event loop.
// uses-cert: stamp GOLD C80C-C96C-43F8-395C
TEST(NetworkStack, StartsNetifThenEventLoop)
{
    FakeNetifApi api;
    boot_shell::NetworkStack stack(api);
    EXPECT_TRUE(stack.start().has_value());
    EXPECT_EQ(api.calls, (std::vector<std::string>{"netif", "loop"}));
}

/// A second start succeeds and asks the chip for nothing.
// uses-cert: stamp GOLD 09C6-555C-70A2-C040
TEST(NetworkStack, SecondStartAsksForNothing)
{
    FakeNetifApi api;
    boot_shell::NetworkStack stack(api);
    EXPECT_TRUE(stack.start().has_value());
    EXPECT_TRUE(stack.start().has_value());
    EXPECT_EQ(api.calls, (std::vector<std::string>{"netif", "loop"}));
}

/// Steps already done by someone else count as done.
// uses-cert: stamp GOLD 8AE7-B51C-6ACC-205F
TEST(NetworkStack, AlreadyStartedIsSuccess)
{
    FakeNetifApi api;
    api.netifCode = boot_shell::kEspErrInvalidState;
    api.loopCode = boot_shell::kEspErrInvalidState;
    boot_shell::NetworkStack stack(api);
    EXPECT_TRUE(stack.start().has_value());
    EXPECT_EQ(api.calls, (std::vector<std::string>{"netif", "loop"}));
}

/// A netif that fails stops the start and is reported.
// uses-cert: stamp GOLD B6A0-1117-2041-6FA4
TEST(NetworkStack, NetifFailureIsReported)
{
    FakeNetifApi api;
    api.netifCode = boot_shell::kEspFail;
    boot_shell::NetworkStack stack(api);
    const auto started = stack.start();
    ASSERT_FALSE(started.has_value());
    EXPECT_EQ(started.error(), boot::BootError::NetworkStackFailed);
    EXPECT_EQ(api.calls, (std::vector<std::string>{"netif"}));
}

/// An event loop that fails is reported, and the next start tries again.
// uses-cert: stamp GOLD D43F-1F1F-AD94-1099
TEST(NetworkStack, LoopFailureIsReportedAndRetried)
{
    FakeNetifApi api;
    api.loopCode = boot_shell::kEspFail;
    boot_shell::NetworkStack stack(api);
    EXPECT_FALSE(stack.start().has_value());
    api.loopCode = boot_shell::kEspOk;
    EXPECT_TRUE(stack.start().has_value());
}

}  // namespace
