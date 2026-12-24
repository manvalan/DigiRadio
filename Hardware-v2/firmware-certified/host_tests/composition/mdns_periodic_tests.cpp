// uses-cert: stamp-file GOLD 1AD3-2D00-1A39-E786
/// @file
/// MdnsPeriodic over a fake responder, a scripted address and the stack
/// status.
#include <gtest/gtest.h>

#include <optional>

#include "composition/mdns_periodic.hpp"
#include "fake_mdns_api.hpp"
#include "net_shell_test_constants.hpp"

namespace {

/// Address reader with a scripted answer.
// uses-cert: stamp GOLD 104D-7B95-FFBB-D05F
class FakeStaMac final : public composition::IStaMac {
public:
    /// The answer of read().
    std::optional<net_shell::MacAddress> mac = net_shell_test::kBoardMac;

    // uses-cert: stamp GOLD 39CD-8834-52B5-7CD6
    [[nodiscard]] std::optional<net_shell::MacAddress> read() const override
    {
        return mac;
    }
};

// uses-cert: stamp GOLD 083E-133B-62C8-A4FB
class MdnsPeriodicTest : public ::testing::Test {
protected:
    net_shell_test::FakeMdnsApi api_;
    FakeStaMac mac_;
    boot::NetworkStackStatusCell stack_;
    composition::MdnsPeriodic work_{api_, mac_, stack_};
    core::Instant<core::ms> now_{core::Delay<core::ms>{0}};
};

}  // namespace

// uses-cert: stamp GOLD A70D-0BA3-B2E5-0D46
TEST_F(MdnsPeriodicTest, AnnouncesTheNameOfTheBoardAtTheFirstTick)
{
    work_.tick(now_);

    EXPECT_TRUE(work_.published());
    EXPECT_EQ(api_.state.hostname, "igiradio-CC4DB4");
    EXPECT_EQ(api_.state.serviceAdds, 1);
}

// uses-cert: stamp GOLD 4E3B-CB01-EE34-E64B
TEST_F(MdnsPeriodicTest, AStackThatFailedAnnouncesNothing)
{
    stack_.set(boot::NetworkStackStatus::Failed);

    work_.tick(now_);

    EXPECT_FALSE(work_.published());
    EXPECT_EQ(api_.state.inits, 0);
}

// uses-cert: stamp GOLD 3A39-FDEC-B32C-713E
TEST_F(MdnsPeriodicTest, WithoutTheAddressNothingIsAnnouncedUntilItComes)
{
    mac_.mac.reset();
    work_.tick(now_);
    EXPECT_FALSE(work_.published());
    EXPECT_EQ(api_.state.inits, 0);

    mac_.mac = net_shell_test::kBoardMac;
    work_.tick(now_);

    EXPECT_TRUE(work_.published());
}

// uses-cert: stamp GOLD 6B6F-E0A8-8261-25CA
TEST_F(MdnsPeriodicTest, AFailedAnnouncementIsTriedAgainAtTheNextTick)
{
    api_.faults.service = net_shell_test::kMdnsFault;
    work_.tick(now_);
    EXPECT_FALSE(work_.published());

    api_.faults.service = boot_shell::kEspOk;
    work_.tick(now_);

    EXPECT_TRUE(work_.published());
}

// uses-cert: stamp GOLD F014-455B-403D-6C43
TEST_F(MdnsPeriodicTest, APublishedAnnouncementIsNeverRepeated)
{
    work_.tick(now_);
    work_.tick(now_);

    EXPECT_EQ(api_.state.hostnameSets, 1);
    EXPECT_EQ(api_.state.serviceAdds, 1);
}
