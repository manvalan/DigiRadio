// uses-cert: stamp-file GOLD 9B39-E20F-4E61-E297
/// @file
/// Host tests of the report of where the joined network is stored: only with
/// an address on the joined network, and nothing is written.

#include <expected>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "../instant_at.hpp"
#include "boot/joined_origin_report.hpp"
#include "mirror_fakes.hpp"

namespace {

using boot::CredentialOrigin;

/// A network of this name.
// uses-cert: stamp GOLD 06E8-86D3-B7F0-90F6
boot::WifiCredentials network(const char* ssid)
{
    return *boot::WifiCredentials::create(ssid, "a-network-words");
}

/// A station that holds an address when told.
// uses-cert: stamp GOLD BC19-17F3-AF18-14F3
class FakeAddress final : public boot::IWifi {
public:
    /// Whether it holds an address.
    bool up = false;

    // uses-cert: stamp GOLD 6E84-3AA3-3823-751A
    std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials& /*credentials*/) override
    {
        return {};
    }

    // uses-cert: stamp GOLD D972-03FE-446A-30B0
    [[nodiscard]] bool isConnected() const override { return up; }

    // uses-cert: stamp GOLD FF64-E554-244B-6D07
    [[nodiscard]] std::string ipAddress() const override { return {}; }
};

/// What the station knows of its link.
// uses-cert: stamp GOLD 20AA-B6F1-A0C0-5B86
struct StationSide {
    FakeAddress station;
    boot::JoinedNetworkRecord joined;
    boot_test::LinkedFake link;
};

/// The stored credentials and what the tasks publish.
// uses-cert: stamp GOLD A40C-C399-9FCE-60D1
struct Stored {
    boot_test::SafeFake production;
    boot_test::SafeFake safe;
    boot::WifiStatusCell status;
};

/// The report over an old production network and a new safe one.
// uses-cert: stamp GOLD FA04-5159-B53C-7EDB
class JoinedOriginReportTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 7EF2-A677-09FD-B65F
    JoinedOriginReportTest()
    {
        stored_.production.state.stored = network("home-old-net");
        stored_.safe.state.stored = network("home-new-net");
    }

    /// A join of the network, asked while the link was down.
    // uses-cert: stamp GOLD CF13-D4FA-2E75-1A93
    void join(const char* ssid)
    {
        wifi_.joined.keep(network(ssid), boot::LinkAtJoin::Down);
        wifi_.link.ssid = ssid;
    }

    /// The address arrives and the task ticks.
    // uses-cert: stamp GOLD 6417-C9E2-7C05-E90B
    void online()
    {
        wifi_.station.up = true;
        report_.tick(test_time::at(core::Delay<core::ms>{0}));
    }

    /// The published origin.
    // uses-cert: stamp GOLD 6BAF-7C4C-58CC-60C6
    [[nodiscard]] std::optional<CredentialOrigin> origin() const
    {
        return stored_.status.read().origin;
    }

    StationSide wifi_;
    Stored stored_;
    boot::JoinedOriginReport report_{{wifi_.station, wifi_.joined,
                                      wifi_.link, stored_.production,
                                      stored_.safe, stored_.status}};
};

}  // namespace

/// The safe network is reported as such and neither namespace is written.
// uses-cert: stamp GOLD 0BEC-99EC-A1B0-48A3
TEST_F(JoinedOriginReportTest, ReportsTheSafeNetworkAndWritesNothing)
{
    join("home-new-net");
    online();
    online();
    EXPECT_EQ(origin(), CredentialOrigin::SafeCopy);
    EXPECT_EQ(stored_.production.state.writes, 0);
    EXPECT_EQ(stored_.safe.state.writes, 0);
}

/// The production network is reported as such.
// uses-cert: stamp GOLD D9F1-1A88-B4B5-E4D8
TEST_F(JoinedOriginReportTest, ReportsTheProductionNetwork)
{
    join("home-old-net");
    online();
    EXPECT_EQ(origin(), CredentialOrigin::Production);
}

/// A network held by neither has no origin.
// uses-cert: stamp GOLD 0705-85D3-57A2-3282
TEST_F(JoinedOriginReportTest, AnUnknownNetworkHasNoOrigin)
{
    join("another-net");
    online();
    EXPECT_EQ(origin(), std::nullopt);
}

/// Nothing is shown before the address arrives.
// uses-cert: stamp GOLD 1E4E-0150-CF1B-7A50
TEST_F(JoinedOriginReportTest, NothingBeforeTheAddress)
{
    join("home-new-net");
    report_.tick(test_time::at(core::Delay<core::ms>{0}));
    EXPECT_EQ(origin(), std::nullopt);
}

/// An address on another network than the joined one proves nothing.
// uses-cert: stamp GOLD 13DD-128C-C79E-A820
TEST_F(JoinedOriginReportTest, AnotherAssociationHasNoOrigin)
{
    join("home-new-net");
    wifi_.link.ssid = "home-old-net";
    online();
    EXPECT_EQ(origin(), std::nullopt);
}

/// Without an address no origin is shown.
// uses-cert: stamp GOLD 9C0B-F782-BB62-E1EE
TEST_F(JoinedOriginReportTest, ALostLinkHidesTheOrigin)
{
    join("home-old-net");
    online();
    wifi_.station.up = false;
    report_.tick(test_time::at(core::Delay<core::ms>{0}));
    EXPECT_EQ(origin(), std::nullopt);
}
