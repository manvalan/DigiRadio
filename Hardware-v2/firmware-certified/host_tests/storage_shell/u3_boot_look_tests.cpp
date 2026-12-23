// uses-cert: stamp-file GOLD 1B87-44CF-0A3B-3040
/// @file
/// Host tests of the one look at U3 of a boot and of the hand-over that
/// follows it, over fakes of the SPI3 host, of the flash and of esp_flash.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "external_flash_test_constants.hpp"
#include "fake_spi_host_api.hpp"
#include "fake_spi_nor.hpp"
#include "platform/board_constants.hpp"
#include "storage/u3_boot_look.hpp"
#include "storage_shell/external_flash_attach.hpp"
#include "storage_test_constants.hpp"

namespace {

using platform::PlatformError;
using storage::ProbeStatus;
using Calls = std::vector<std::string>;

/// SPI3 with a flash behind the raw device.
// uses-cert: stamp GOLD F257-0CB9-C689-313E
class U3Host final : public platform::ISpiHostApi {
public:
    // uses-cert: stamp GOLD 585B-369A-64CA-AD10
    [[nodiscard]] platform::PlatformStatus initialize(
        const platform::SpiBusSetup& setup) override
    {
        return wires.initialize(setup);
    }

    // uses-cert: stamp GOLD 6729-9FE0-BFF1-A2EA
    [[nodiscard]] platform::PlatformStatus release() override
    {
        return wires.release();
    }

    // uses-cert: stamp GOLD 6AFD-E1D1-D2F4-47A1
    [[nodiscard]] platform::PlatformResult<platform::SpiHandleId> addDevice(
        const platform::SpiDeviceConfig& config) override
    {
        return wires.addDevice(config);
    }

    // uses-cert: stamp GOLD 822D-DE41-FFD8-6A98
    [[nodiscard]] platform::PlatformStatus removeDevice(
        platform::SpiHandleId device) override
    {
        return wires.removeDevice(device);
    }

    // uses-cert: stamp GOLD DEB0-D21B-EAA7-D251
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
        platform::SpiHandleId device, const platform::SpiFrame& frame) override
    {
        const auto moved = wires.transfer(device, frame);
        if (!moved) {
            return moved;
        }
        return flash.transfer(frame.out, frame.in);
    }

    /// Setup calls and devices.
    platform_test::FakeSpiHostApi wires;
    /// The part.
    storage_test::FakeSpiNor flash{storage_test::kGd25q128Answer,
                                   storage_test::kRawFlashBytes};
};

/// Pads that note whether the bus was up when they were released.
// uses-cert: stamp GOLD 8418-943D-FEFD-20E0
class FakePads final : public storage::IU3Pads {
public:
    // uses-cert: stamp GOLD 8160-951D-EEE5-66E7
    explicit FakePads(const U3Host& host) : host_{host} {}

    [[nodiscard]] platform::PlatformResult<storage::DoSample>
    // uses-cert: stamp GOLD 526F-6D53-6595-BE25
    recover() override
    {
        steps.emplace_back("recover");
        busUp.push_back(host_.wires.up);
        return idle;
    }

    // uses-cert: stamp GOLD 994E-9ADB-6680-C8E5
    [[nodiscard]] platform::PlatformStatus release() override
    {
        steps.emplace_back("release");
        return result;
    }

    std::vector<bool> busUp;
    platform::PlatformStatus result{};
    platform::PlatformResult<storage::DoSample> idle{
        storage::DoSample{core::PinLevel::Low, core::PinLevel::High}};
    Calls steps;

private:
    const U3Host& host_;
};

/// esp_flash that notes what is on SPI3 when it takes U3.
// uses-cert: stamp GOLD 72CB-160A-5731-1B09
class FakeEspFlash final : public storage_shell::IEspFlashApi {
public:
    // uses-cert: stamp GOLD DB95-CA00-38CE-359E
    explicit FakeEspFlash(const U3Host& host) : host_{host} {}

    // uses-cert: stamp GOLD 5EEE-A098-6599-CD99
    [[nodiscard]] platform::PlatformStatus add(
        core::Frequency<core::Hz> /*clock*/) override
    {
        rawDevices.push_back(host_.wires.devices.size());
        busUp = host_.wires.up;
        return {};
    }

    // uses-cert: stamp GOLD 7EB2-1D66-B214-AEB3
    [[nodiscard]] platform::PlatformStatus init() override { return {}; }

    // uses-cert: stamp GOLD 76E2-7612-7872-2F80
    [[nodiscard]] platform::PlatformResult<storage::JedecId> readId() override
    {
        return storage_test::kProbed;
    }

    [[nodiscard]] platform::PlatformResult<storage::PartitionHandle>
    // uses-cert: stamp GOLD 6C3D-9207-F8BD-A60C
    registerPartition(const core::FlashRegion& /*region*/,
                      const storage::PartitionLabel& /*label*/) override
    {
        return storage::PartitionHandle::make(&storage_test::kProbed);
    }

    // uses-cert: stamp GOLD 698D-FC45-4421-0AEA
    void remove() override {}

    std::vector<std::size_t> rawDevices;
    bool busUp = false;

private:
    const U3Host& host_;
};

/// The look over fakes.
// uses-cert: stamp GOLD 8A63-7DFB-9CDC-F37B
struct Rig {
    U3Host host;
    FakePads pads{host};
    storage_test::FakeTime time;
    storage::U3BootLook boot{{host, pads, time, time}};
};

/// Expects a look that nothing may be attached after.
// uses-cert: stamp GOLD E905-946F-3611-4FCE
void expectUnread(const storage::U3Look& look, PlatformError error)
{
    EXPECT_EQ(look.probe.status(), ProbeStatus::ReadFailed);
    EXPECT_FALSE(look.identity.readId);
    ASSERT_FALSE(look.outcome);
    EXPECT_EQ(look.outcome.error(), error);
}

// uses-cert: stamp GOLD 8316-0AFE-8C5F-A664
TEST(U3BootLook, OpensSpi3OnTheBoardPins)
{
    Rig rig;
    static_cast<void>(rig.boot.look());
    ASSERT_TRUE(rig.host.wires.lastSetup);
    const platform::SpiBusPins pins = rig.host.wires.lastSetup->pins;
    EXPECT_EQ(pins.sclk, platform::kPinExtFlashSclk);
    EXPECT_EQ(pins.mosi, platform::kPinExtFlashMosi);
    EXPECT_EQ(pins.miso, platform::kPinExtFlashMiso);
}

// uses-cert: stamp GOLD 6400-4772-2A8A-E870
TEST(U3BootLook, ReleasesThePadsBeforeTheBus)
{
    Rig rig;
    static_cast<void>(rig.boot.look());
    EXPECT_EQ(rig.pads.busUp, std::vector<bool>{false});
}

// uses-cert: stamp GOLD F04A-7BB2-DEF2-85AE
TEST(U3BootLook, RecoversThePartBeforeItReleasesThePads)
{
    Rig rig;
    static_cast<void>(rig.boot.look());
    EXPECT_EQ(rig.pads.steps, (Calls{"recover", "release"}));
}

// uses-cert: stamp GOLD 5B73-C458-385B-3AC5
TEST(U3BootLook, KeepsTheDoSampleOfTheRecovery)
{
    Rig rig;
    const storage::U3Look& look = rig.boot.look();
    ASSERT_TRUE(look.idle);
    EXPECT_EQ(look.idle->pulledDown, core::PinLevel::Low);
    EXPECT_EQ(look.idle->pulledUp, core::PinLevel::High);
}

// uses-cert: stamp GOLD 0FE5-27DF-14C7-46EE
TEST(U3BootLook, ARecoveryThatFailsLeavesTheBusClosed)
{
    Rig rig;
    rig.pads.idle = std::unexpected{PlatformError::Driver};
    expectUnread(rig.boot.look(), PlatformError::NotPowered);
    EXPECT_TRUE(rig.host.wires.calls.empty());
}

// uses-cert: stamp GOLD 43B1-E84E-B9B3-7374
TEST(U3BootLook, ReadsTheIdentityAndRemovesTheRawDevice)
{
    Rig rig;
    const storage::U3Look& look = rig.boot.look();
    EXPECT_TRUE(look.outcome);
    EXPECT_EQ(look.probe.status(), ProbeStatus::Read);
    EXPECT_EQ(look.identity.part, storage::FlashPart::Gd25q128);
    const std::string add =
        "add " + std::to_string(platform::kPinExtFlashCs.value());
    EXPECT_EQ(rig.host.wires.calls, (Calls{"init", add, "remove"}));
    EXPECT_TRUE(rig.host.wires.devices.empty());
    EXPECT_TRUE(rig.host.wires.up);
}

// uses-cert: stamp GOLD 76B8-24CC-6A6E-91CB
TEST(U3BootLook, TheRawDeviceIsGoneWhenEspFlashTakesU3)
{
    Rig rig;
    FakeEspFlash esp{rig.host};
    storage_shell::ExternalFlashAttach attach{esp};
    const auto id = rig.boot.look().probe.id();
    ASSERT_TRUE(id);
    EXPECT_TRUE(attach.attach(*id));
    EXPECT_EQ(esp.rawDevices, std::vector<std::size_t>{0});
    EXPECT_TRUE(esp.busUp);
}

// uses-cert: stamp GOLD EE39-F9C3-2C45-BCA7
TEST(U3BootLook, LooksOnlyOnce)
{
    Rig rig;
    static_cast<void>(rig.boot.look());
    const Calls calls = rig.host.wires.calls;
    const std::size_t frames = rig.host.flash.frames().size();
    EXPECT_TRUE(rig.boot.look().outcome);
    EXPECT_EQ(rig.host.wires.calls, calls);
    EXPECT_EQ(rig.host.flash.frames().size(), frames);
    EXPECT_EQ(rig.pads.busUp.size(), 1U);
}

// uses-cert: stamp GOLD 7636-D95F-B6F0-7FBA
TEST(U3BootLook, ABusThatDoesNotOpenIsNotPowered)
{
    Rig rig;
    rig.host.wires.failing = "init";
    expectUnread(rig.boot.look(), PlatformError::NotPowered);
    EXPECT_EQ(rig.host.wires.calls, Calls{"init"});
}

// uses-cert: stamp GOLD 9824-A8F6-84C0-F9FD
TEST(U3BootLook, PadsThatDoNotReleaseLeaveTheBusClosed)
{
    Rig rig;
    rig.pads.result = std::unexpected{PlatformError::Driver};
    expectUnread(rig.boot.look(), PlatformError::NotPowered);
    EXPECT_TRUE(rig.host.wires.calls.empty());
}

// uses-cert: stamp GOLD 56B1-F7CF-4559-9462
TEST(U3BootLook, ADeviceThatIsNotAddedReadsNothing)
{
    Rig rig;
    rig.host.wires.failing =
        "add " + std::to_string(platform::kPinExtFlashCs.value());
    expectUnread(rig.boot.look(), PlatformError::Driver);
    EXPECT_TRUE(rig.host.flash.frames().empty());
}

// uses-cert: stamp GOLD 2034-3A2B-78D4-CF55
TEST(U3BootLook, ADeviceThatStaysOnTheBusAllowsNoHandOver)
{
    Rig rig;
    rig.host.wires.failing = "remove";
    expectUnread(rig.boot.look(), PlatformError::Driver);
}

// uses-cert: stamp GOLD B914-D983-B6AC-AFC4
TEST(U3BootLook, APartThatFailsAfterItsIdDoesNotPass)
{
    Rig rig;
    rig.host.flash.failOn(storage::kOpReadStatus);
    const storage::U3Look& look = rig.boot.look();
    EXPECT_EQ(look.probe.status(), ProbeStatus::ReadFailed);
    EXPECT_TRUE(look.identity.readId);
    EXPECT_FALSE(look.outcome);
}

}  // namespace
