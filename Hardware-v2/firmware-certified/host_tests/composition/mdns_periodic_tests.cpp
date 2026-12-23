// uses-cert: stamp-file GOLD 76A7-B6C0-1057-797C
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
// uses-cert: stamp GOLD E925-726C-F11B-8DBA
class FakeStaMac final : public composition::IStaMac {
public:
    /// The answer of read().
    std::optional<net_shell::MacAddress> mac = net_shell_test::kBoardMac;

    // uses-cert: stamp GOLD F798-7FE8-E0D3-ED5D
    [[nodiscard]] std::optional<net_shell::MacAddress> read() const override
    {
        return mac;
    }
};

// uses-cert: stamp GOLD 3B13-ABDA-84EB-C41E
class MdnsPeriodicTest : public ::testing::Test {
protected:
    net_shell_test::FakeMdnsApi api_;
    FakeStaMac mac_;
    boot::NetworkStackStatusCell stack_;
    composition::MdnsPeriodic work_{api_, mac_, stack_};
    core::Instant<core::ms> now_{core::Delay<core::ms>{0}};
};

}  // namespace

// uses-cert: stamp GOLD A548-BBBB-4617-7A14
TEST_F(MdnsPeriodicTest, AnnouncesTheNameOfTheBoardAtTheFirstTick)
{
    work_.tick(now_);

    EXPECT_TRUE(work_.published());
    EXPECT_EQ(api_.state.hostname, "igiradio-CC4DB4");
    EXPECT_EQ(api_.state.serviceAdds, 1);
}

// uses-cert: stamp GOLD 5FC0-7D49-55F9-1D13
TEST_F(MdnsPeriodicTest, AStackThatFailedAnnouncesNothing)
{
    stack_.set(boot::NetworkStackStatus::Failed);

    work_.tick(now_);

    EXPECT_FALSE(work_.published());
    EXPECT_EQ(api_.state.inits, 0);
}

// uses-cert: stamp GOLD 2950-16E7-33A0-94E0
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

// uses-cert: stamp GOLD 444B-AAE1-3926-6C0B
TEST_F(MdnsPeriodicTest, AFailedAnnouncementIsTriedAgainAtTheNextTick)
{
    api_.faults.service = net_shell_test::kMdnsFault;
    work_.tick(now_);
    EXPECT_FALSE(work_.published());

    api_.faults.service = boot_shell::kEspOk;
    work_.tick(now_);

    EXPECT_TRUE(work_.published());
}

// uses-cert: stamp GOLD 379F-7DCA-6B09-4D80
TEST_F(MdnsPeriodicTest, APublishedAnnouncementIsNeverRepeated)
{
    work_.tick(now_);
    work_.tick(now_);

    EXPECT_EQ(api_.state.hostnameSets, 1);
    EXPECT_EQ(api_.state.serviceAdds, 1);
}
