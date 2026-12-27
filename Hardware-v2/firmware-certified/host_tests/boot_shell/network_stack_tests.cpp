// uses-cert: stamp-file GOLD A9D6-F604-F7AF-7D41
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

/// The event loop comes first: it does not depend on the netif.
// uses-cert: stamp GOLD 149D-0029-98AA-AB00
TEST(NetworkStack, StartsTheEventLoopThenTheNetif)
{
    FakeNetifApi api;
    boot_shell::NetworkStack stack(api);
    EXPECT_FALSE(stack.eventLoopReady());
    EXPECT_TRUE(stack.start().has_value());
    EXPECT_EQ(api.calls, (std::vector<std::string>{"loop", "netif"}));
    EXPECT_TRUE(stack.eventLoopReady());
}

/// A second start succeeds and asks the chip for nothing.
// uses-cert: stamp GOLD 15DB-D3FE-7031-0E5F
TEST(NetworkStack, SecondStartAsksForNothing)
{
    FakeNetifApi api;
    boot_shell::NetworkStack stack(api);
    EXPECT_TRUE(stack.start().has_value());
    EXPECT_TRUE(stack.start().has_value());
    EXPECT_EQ(api.calls, (std::vector<std::string>{"loop", "netif"}));
}

/// Steps already done by someone else count as done.
// uses-cert: stamp GOLD 4659-466D-2018-7F42
TEST(NetworkStack, AlreadyStartedIsSuccess)
{
    FakeNetifApi api;
    api.netifCode = boot_shell::kEspErrInvalidState;
    api.loopCode = boot_shell::kEspErrInvalidState;
    boot_shell::NetworkStack stack(api);
    EXPECT_TRUE(stack.start().has_value());
    EXPECT_TRUE(stack.eventLoopReady());
}

/// A netif that fails is reported, and the loop exists all the same.
// uses-cert: stamp GOLD DA9C-4472-6212-C682
TEST(NetworkStack, NetifFailureStillCreatesTheLoopFirst)
{
    FakeNetifApi api;
    api.netifCode = boot_shell::kEspFail;
    boot_shell::NetworkStack stack(api);
    const auto started = stack.start();
    ASSERT_FALSE(started.has_value());
    EXPECT_EQ(started.error(), boot::BootError::NetworkStackFailed);
    EXPECT_EQ(api.calls, (std::vector<std::string>{"loop", "netif"}));
    EXPECT_TRUE(stack.eventLoopReady());
}

/// The next start asks only for the netif that failed.
// uses-cert: stamp GOLD BE93-A686-CA8A-07C8
TEST(NetworkStack, RetryAfterNetifFailureAsksOnlyForTheNetif)
{
    FakeNetifApi api;
    api.netifCode = boot_shell::kEspFail;
    boot_shell::NetworkStack stack(api);
    EXPECT_FALSE(stack.start().has_value());
    api.calls.clear();
    api.netifCode = boot_shell::kEspOk;
    EXPECT_TRUE(stack.start().has_value());
    EXPECT_EQ(api.calls, (std::vector<std::string>{"netif"}));
}

/// A loop that fails does not hold the netif back, and only the loop is
/// tried again.
// uses-cert: stamp GOLD ECF6-1818-F46D-5416
TEST(NetworkStack, LoopFailureIsReportedAndRetriedAlone)
{
    FakeNetifApi api;
    api.loopCode = boot_shell::kEspFail;
    boot_shell::NetworkStack stack(api);
    EXPECT_FALSE(stack.start().has_value());
    EXPECT_FALSE(stack.eventLoopReady());
    EXPECT_EQ(api.calls, (std::vector<std::string>{"loop", "netif"}));
    api.calls.clear();
    api.loopCode = boot_shell::kEspOk;
    EXPECT_TRUE(stack.start().has_value());
    EXPECT_EQ(api.calls, (std::vector<std::string>{"loop"}));
}

}  // namespace
