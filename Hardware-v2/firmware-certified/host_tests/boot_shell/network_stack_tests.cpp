// uses-cert: stamp-file GOLD 97F9-B3F9-72DE-C154
/// @file
/// Host tests of the network stack start: order, idempotence and failures.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/network_stack.hpp"

namespace {

/// Seam that records the calls and answers with the codes it is given.
// uses-cert: stamp GOLD 29EB-60FA-DA8B-1E48
class FakeNetifApi final : public boot_shell::IEspNetifApi {
public:
    /// Records the call and answers with the netif code.
    // uses-cert: stamp GOLD 0D98-8E10-C4DF-2F03
    boot_shell::EspResult<void> initNetif() override
    {
        calls.emplace_back("netif");
        return answer(netifCode);
    }

    /// Records the call and answers with the loop code.
    // uses-cert: stamp GOLD 567D-A585-DFEB-6F8A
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
    // uses-cert: stamp GOLD D70D-EE99-0353-C39A
    static boot_shell::EspResult<void> answer(boot_shell::EspCode code)
    {
        using Result = boot_shell::EspResult<void>;
        return code == boot_shell::kEspOk ? Result{}
                                          : Result{std::unexpected(code)};
    }
};

/// The netif comes before the event loop.
// uses-cert: stamp GOLD 1AA1-9DF1-87B7-3AF4
TEST(NetworkStack, StartsNetifThenEventLoop)
{
    FakeNetifApi api;
    boot_shell::NetworkStack stack(api);
    EXPECT_TRUE(stack.start().has_value());
    EXPECT_EQ(api.calls, (std::vector<std::string>{"netif", "loop"}));
}

/// A second start succeeds and asks the chip for nothing.
// uses-cert: stamp GOLD 6883-4782-5DDC-5F43
TEST(NetworkStack, SecondStartAsksForNothing)
{
    FakeNetifApi api;
    boot_shell::NetworkStack stack(api);
    EXPECT_TRUE(stack.start().has_value());
    EXPECT_TRUE(stack.start().has_value());
    EXPECT_EQ(api.calls, (std::vector<std::string>{"netif", "loop"}));
}

/// Steps already done by someone else count as done.
// uses-cert: stamp GOLD B8C7-C031-5998-4620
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
// uses-cert: stamp GOLD 75C6-E753-DFAF-ACA2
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
// uses-cert: stamp GOLD 8B5E-DFC6-7D1B-B955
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
