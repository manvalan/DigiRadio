// uses-cert: stamp-file GOLD BA45-C16F-BE47-E37C
/// @file
/// Host tests of the adoption of the safe network: only with an address,
/// once, never over a person's save or an unreadable record.

#include <expected>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "../instant_at.hpp"
#include "boot/safe_copy_adoption.hpp"
#include "mirror_fakes.hpp"

namespace {

using boot::CredentialOrigin;

/// A network of this name.
// uses-cert: stamp GOLD 6C77-8D00-B1F3-9BA0
boot::WifiCredentials network(const char* ssid)
{
    return *boot::WifiCredentials::create(ssid, "a-network-words");
}

/// A station that holds an address when told.
// uses-cert: stamp GOLD 249B-2F8D-B9A3-0D86
class FakeAddress final : public boot::IWifi {
public:
    /// Whether it holds an address.
    bool up = false;

    // uses-cert: stamp GOLD D51E-9404-8B7A-80F9
    std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials& /*credentials*/) override
    {
        return {};
    }

    // uses-cert: stamp GOLD F503-9AD1-9090-FAE5
    [[nodiscard]] bool isConnected() const override { return up; }

    // uses-cert: stamp GOLD 3B50-E96B-156F-765E
    [[nodiscard]] std::string ipAddress() const override { return {}; }
};

/// The production record: what it reads as, and the saves it was asked.
// uses-cert: stamp GOLD 0991-5BA3-ED4A-0D65
class FakeProduction final : public boot::IWifiCredentialSource,
                             public boot::IWifiCredentialSink {
public:
    /// What a read gives.
    std::expected<boot::WifiCredentials, boot::CredError> held =
        std::unexpected(boot::CredError::SsidMissing);
    /// Saves asked.
    int saves = 0;
    /// Whether a save fails.
    std::optional<boot::CredError> failure;

    // uses-cert: stamp GOLD C6CF-4A95-A3A4-0F1D
    [[nodiscard]] std::expected<boot::WifiCredentials, boot::CredError> read()
        const override
    {
        return held;
    }

    // uses-cert: stamp GOLD 3563-FB42-B6A3-66CB
    std::expected<void, boot::CredError> save(
        const boot::WifiCredentials& credentials) override
    {
        ++saves;
        if (failure) {
            return std::unexpected(*failure);
        }
        held = credentials;
        return {};
    }
};

/// What the station knows of its link.
// uses-cert: stamp GOLD BCDF-89C7-7356-D884
struct StationSide {
    FakeAddress station;
    boot::JoinedNetworkRecord joined;
    boot_test::LinkedFake link;
};

/// The stored credentials and what the tasks publish.
// uses-cert: stamp GOLD AF68-206B-34A9-30D6
struct Stored {
    FakeProduction production;
    boot_test::SafeFake safe;
    boot::CredentialRevisionCell revisions;
    boot::WifiStatusCell status;
};

/// The adoption over an old production network and a new safe one.
// uses-cert: stamp GOLD C739-63DE-FA08-78E6
class SafeCopyAdoptionTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 899A-86CE-8A07-1A40
    SafeCopyAdoptionTest()
    {
        stored_.production.held = network("home-old-net");
        stored_.safe.state.stored = network("home-new-net");
    }

    /// A join of the network, asked while the link was down.
    // uses-cert: stamp GOLD DCD2-7670-5953-5D56
    void join(const char* ssid)
    {
        wifi_.joined.keep(network(ssid), boot::LinkAtJoin::Down);
        wifi_.link.ssid = ssid;
    }

    /// The address arrives and the task ticks.
    // uses-cert: stamp GOLD 3F68-446F-C236-C65D
    void online()
    {
        wifi_.station.up = true;
        adoption_.tick(test_time::at(core::Delay<core::ms>{0}));
    }

    /// The published origin.
    // uses-cert: stamp GOLD FD1C-0978-1AE1-C27F
    [[nodiscard]] std::optional<CredentialOrigin> origin() const
    {
        return stored_.status.read().origin;
    }

    StationSide wifi_;
    Stored stored_;
    boot::SafeCopyAdoption adoption_{
        {wifi_.station,
         wifi_.joined,
         wifi_.link,
         {stored_.production, stored_.production},
         stored_.safe,
         stored_.revisions,
         stored_.status}};
};

}  // namespace

/// The safe network with an address is saved as the production one, once.
// uses-cert: stamp GOLD 9C85-7999-FA50-AB55
TEST_F(SafeCopyAdoptionTest, AdoptsTheSafeNetworkOnce)
{
    join("home-new-net");
    online();
    online();
    EXPECT_EQ(stored_.production.saves, 1);
    EXPECT_EQ(stored_.production.held->ssid(), "home-new-net");
    EXPECT_EQ(stored_.safe.state.writes, 0);
    EXPECT_EQ(origin(), CredentialOrigin::SafeCopy);
}

/// Nothing is written before the address arrives.
// uses-cert: stamp GOLD 6047-D080-32CD-80CB
TEST_F(SafeCopyAdoptionTest, NothingBeforeTheAddress)
{
    join("home-new-net");
    adoption_.tick(test_time::at(core::Delay<core::ms>{0}));
    EXPECT_EQ(stored_.production.saves, 0);
    EXPECT_EQ(origin(), std::nullopt);
}

/// An address on another network than the joined one proves nothing.
// uses-cert: stamp GOLD EE5E-9E65-803B-6877
TEST_F(SafeCopyAdoptionTest, AnotherAssociationIsNotAdopted)
{
    join("home-new-net");
    wifi_.link.ssid = "home-old-net";
    online();
    EXPECT_EQ(stored_.production.saves, 0);
}

/// The production network is left as it is.
// uses-cert: stamp GOLD BF2D-72BB-51D0-0F7F
TEST_F(SafeCopyAdoptionTest, TheProductionNetworkIsNotRewritten)
{
    join("home-old-net");
    online();
    EXPECT_EQ(stored_.production.saves, 0);
    EXPECT_EQ(origin(), CredentialOrigin::Production);
}

/// Credentials a person saved since the boot are never replaced.
// uses-cert: stamp GOLD 7D20-0016-E1D3-75F2
TEST_F(SafeCopyAdoptionTest, APersonsSaveIsNotReplaced)
{
    stored_.revisions.advance();
    join("home-new-net");
    online();
    EXPECT_EQ(stored_.production.saves, 0);
    EXPECT_EQ(origin(), CredentialOrigin::SafeCopy);
}

/// A record that cannot be read is left as it is.
// uses-cert: stamp GOLD 7BC9-3741-123A-4CA5
TEST_F(SafeCopyAdoptionTest, AnUnreadableRecordIsLeft)
{
    stored_.production.held =
        std::unexpected(boot::CredError::StoreUnavailable);
    join("home-new-net");
    online();
    EXPECT_EQ(stored_.production.saves, 0);
}

/// With no production record the safe network is adopted.
// uses-cert: stamp GOLD 674C-B5CF-A733-F17E
TEST_F(SafeCopyAdoptionTest, AnEmptyRecordIsFilled)
{
    stored_.production.held = std::unexpected(boot::CredError::SsidMissing);
    join("home-new-net");
    online();
    EXPECT_EQ(stored_.production.saves, 1);
}

/// A failed save is not tried again on the same join.
// uses-cert: stamp GOLD BD63-A8D9-1E27-C9FB
TEST_F(SafeCopyAdoptionTest, AFailedSaveIsNotRepeated)
{
    stored_.production.failure = boot::CredError::StoreUnavailable;
    join("home-new-net");
    online();
    online();
    EXPECT_EQ(stored_.production.saves, 1);
}

/// Without an address no origin is shown.
// uses-cert: stamp GOLD 1A2F-2F1D-F608-5E9E
TEST_F(SafeCopyAdoptionTest, ALostLinkHidesTheOrigin)
{
    join("home-old-net");
    online();
    wifi_.station.up = false;
    adoption_.tick(test_time::at(core::Delay<core::ms>{0}));
    EXPECT_EQ(origin(), std::nullopt);
}
