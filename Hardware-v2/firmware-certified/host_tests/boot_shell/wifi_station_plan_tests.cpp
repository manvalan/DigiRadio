// uses-cert: stamp-file GOLD 173F-4EAF-FFAC-2998
/// @file
/// Host tests of the station with a plan: each retry joins the network the
/// plan names, a save waiting wins, and no survey while online.

#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "../instant_at.hpp"
#include "boot/join_plan.hpp"
#include "boot_shell/scan_turn.hpp"
#include "boot_shell/wifi_station.hpp"
#include "fake_esp_wifi_api.hpp"
#include "shell_test_constants.hpp"

namespace {

using test_time::at;
using Delay = core::Delay<core::ms>;
constexpr char kOld[] = "home-old-net";
constexpr char kNew[] = "home-new-net";

/// A network of this name.
// uses-cert: stamp GOLD 6DFF-CCB8-19A3-047C
boot::WifiCredentials network(const char* ssid)
{
    return *boot::WifiCredentials::create(ssid,
                                          boot_shell_test::kTestPassphrase);
}

/// A plan that names what the test says and counts its surveys.
// uses-cert: stamp GOLD 9A32-A877-1B2B-C4A1
class FakePlan final : public boot::IJoinPlan {
public:
    /// The network named.
    std::optional<boot::WifiCredentials> named;
    /// Surveys asked.
    int surveys = 0;

    /// Failures told, the last one.
    std::optional<boot::JoinFailure> told;

    // uses-cert: stamp GOLD 7C76-7186-2540-B744
    void noteFailure(const boot::JoinFailure& failure) override
    {
        told = failure;
    }

    // uses-cert: stamp GOLD 2826-AD83-57E2-FFDB
    void survey() override { ++surveys; }

    // uses-cert: stamp GOLD 8731-33F0-AAEB-BD9D
    [[nodiscard]] std::optional<boot::WifiCredentials> choice()
        const override
    {
        return named;
    }
};

/// The station joined to the old network, with a plan.
// uses-cert: stamp GOLD 8CB3-DC18-AB23-2D6A
class WifiStationPlanTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD C92B-F77F-9DEB-5F49
    WifiStationPlanTest()
    {
        station_.follow(plan_);
        EXPECT_TRUE(station_.connect(network(kOld)));
    }

    /// Ticks once a second up to the instant.
    // uses-cert: stamp GOLD DA91-95AD-DB99-95EF
    void runTo(Delay last)
    {
        for (; now_ <= last;
             now_ = now_ + Delay{boot_shell_test::kPlanStepMs}) {
            station_.tick(at(now_));
        }
    }

    /// Times the driver was asked to join.
    // uses-cert: stamp GOLD 0D8B-1758-F280-AD4C
    [[nodiscard]] int joins() const
    {
        int count = 0;
        for (const auto& call : api_.state.calls) {
            count += call == "join" ? 1 : 0;
        }
        return count;
    }

    boot_shell_test::FakeEspWifiApi api_;
    boot_shell::ScanTurn turn_;
    boot_shell::WifiStation station_{api_, turn_};
    FakePlan plan_;
    Delay now_{0};
};

}  // namespace

/// The retry after a lost join is made with the network the plan names.
// uses-cert: stamp GOLD 487A-9765-B804-F9E3
TEST_F(WifiStationPlanTest, ARetryJoinsTheNamedNetwork)
{
    plan_.named = network(kNew);
    runTo(Delay{boot_shell_test::kPlanFirstRetryMs});
    EXPECT_EQ(plan_.surveys, 1);
    EXPECT_EQ(api_.state.configuredSsid, kNew);
    EXPECT_EQ(joins(), 2);
}

/// The same network is joined again without new settings.
// uses-cert: stamp GOLD 9719-2292-4AC9-68D1
TEST_F(WifiStationPlanTest, TheSameNetworkIsNotSetAgain)
{
    plan_.named = network(kOld);
    api_.state.calls.clear();
    runTo(Delay{boot_shell_test::kPlanFirstRetryMs});
    EXPECT_EQ(api_.state.calls, (std::vector<std::string>{"join"}));
}

/// A plan that names nothing leaves the retry as it was.
// uses-cert: stamp GOLD 094A-87C9-165E-937D
TEST_F(WifiStationPlanTest, NoChoiceRetriesTheSame)
{
    api_.state.calls.clear();
    runTo(Delay{boot_shell_test::kPlanFirstRetryMs});
    EXPECT_EQ(plan_.surveys, 1);
    EXPECT_EQ(api_.state.calls, (std::vector<std::string>{"join"}));
}

/// Online, the plan is never asked.
// uses-cert: stamp GOLD 9201-06AA-E867-8589
TEST_F(WifiStationPlanTest, OnlineNeverSurveys)
{
    api_.setAddress(boot_shell_test::kPlanAddress);
    runTo(Delay{boot_shell_test::kPlanLongMs});
    EXPECT_EQ(plan_.surveys, 0);
}

/// Credentials waiting to be joined win over the plan.
// uses-cert: stamp GOLD 76D1-8EE5-C64E-E46E
TEST_F(WifiStationPlanTest, ASaveWaitingWins)
{
    plan_.named = network(kNew);
    EXPECT_TRUE(station_.connect(network("home-saved-net")));
    runTo(Delay{boot_shell_test::kPlanFirstRetryMs});
    EXPECT_EQ(api_.state.configuredSsid, "home-saved-net");
    EXPECT_EQ(plan_.surveys, 0);
}

/// A join that ended in a refused password is told to the plan with the
/// network that was tried.
// uses-cert: stamp GOLD D4BF-61B1-DF7E-EB18
TEST_F(WifiStationPlanTest, ARefusedPasswordIsToldWithItsNetwork)
{
    api_.state.failure = boot::JoinFailureCause::Authentication;
    runTo(Delay{boot_shell_test::kPlanFirstRetryMs});
    ASSERT_TRUE(plan_.told);
    EXPECT_EQ(plan_.told->network.ssid(), kOld);
    EXPECT_EQ(plan_.told->cause, boot::JoinFailureCause::Authentication);
}

/// With no failure reported nothing is told.
// uses-cert: stamp GOLD D308-7939-B765-8602
TEST_F(WifiStationPlanTest, NoFailureTellsNothing)
{
    runTo(Delay{boot_shell_test::kPlanFirstRetryMs});
    EXPECT_FALSE(plan_.told);
}
