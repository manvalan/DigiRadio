// uses-cert: stamp-file GOLD 32CC-329F-2C9E-FAEC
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
// uses-cert: stamp GOLD E8F3-3968-2A55-A26A
class U3Host final : public platform::ISpiHostApi {
public:
    // uses-cert: stamp GOLD 25DD-DCE2-3309-A260
    [[nodiscard]] platform::PlatformStatus initialize(
        const platform::SpiBusSetup& setup) override
    {
        return wires.initialize(setup);
    }

    // uses-cert: stamp GOLD 96CB-5BDA-741F-8F74
    [[nodiscard]] platform::PlatformStatus release() override
    {
        return wires.release();
    }

    // uses-cert: stamp GOLD 4030-8BFF-4A60-D06E
    [[nodiscard]] platform::PlatformResult<platform::SpiHandleId> addDevice(
        const platform::SpiDeviceConfig& config) override
    {
        return wires.addDevice(config);
    }

    // uses-cert: stamp GOLD B7D8-389E-3113-FED8
    [[nodiscard]] platform::PlatformStatus removeDevice(
        platform::SpiHandleId device) override
    {
        return wires.removeDevice(device);
    }

    // uses-cert: stamp GOLD B843-E9ED-8C13-EFDF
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
// uses-cert: stamp GOLD 762A-CCE8-A136-A0A8
class FakePads final : public storage::IU3Pads {
public:
    // uses-cert: stamp GOLD C111-9570-1D5E-E3B1
    explicit FakePads(const U3Host& host) : host_{host} {}

    [[nodiscard]] platform::PlatformResult<storage::DoSample>
    // uses-cert: stamp GOLD 424A-5E4C-10D5-057C
    recover() override
    {
        steps.emplace_back("recover");
        busUp.push_back(host_.wires.up);
        return idle;
    }

    // uses-cert: stamp GOLD CDEF-BA10-5882-1130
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
// uses-cert: stamp GOLD 8010-0C0B-1CD4-5184
class FakeEspFlash final : public storage_shell::IEspFlashApi {
public:
    // uses-cert: stamp GOLD BEE8-28FC-AFFB-F5C7
    explicit FakeEspFlash(const U3Host& host) : host_{host} {}

    // uses-cert: stamp GOLD 5A6A-3E08-9C4D-1F86
    [[nodiscard]] platform::PlatformStatus add(
        core::Frequency<core::Hz> /*clock*/) override
    {
        rawDevices.push_back(host_.wires.devices.size());
        busUp = host_.wires.up;
        return {};
    }

    // uses-cert: stamp GOLD 6484-110B-70C1-FEEB
    [[nodiscard]] platform::PlatformStatus init() override { return {}; }

    // uses-cert: stamp GOLD 03B6-4144-A4C3-B287
    [[nodiscard]] platform::PlatformResult<storage::JedecId> readId() override
    {
        return storage_test::kProbed;
    }

    [[nodiscard]] platform::PlatformResult<storage::PartitionHandle>
    // uses-cert: stamp GOLD A899-3F67-3510-5FCD
    registerPartition(const core::FlashRegion& /*region*/,
                      const storage::PartitionLabel& /*label*/) override
    {
        return storage::PartitionHandle::make(&storage_test::kProbed);
    }

    // uses-cert: stamp GOLD 83C7-3E9C-F2B8-72AB
    void remove() override {}

    std::vector<std::size_t> rawDevices;
    bool busUp = false;

private:
    const U3Host& host_;
};

/// The look over fakes.
// uses-cert: stamp GOLD EAC8-B420-05DE-BFC2
struct Rig {
    U3Host host;
    FakePads pads{host};
    storage_test::FakeTime time;
    storage::U3BootLook boot{{host, pads, time, time}};
};

/// Expects a look that nothing may be attached after.
// uses-cert: stamp GOLD E4EC-1EE1-A951-369E
void expectUnread(const storage::U3Look& look, PlatformError error)
{
    EXPECT_EQ(look.probe.status(), ProbeStatus::ReadFailed);
    EXPECT_FALSE(look.identity.readId);
    ASSERT_FALSE(look.outcome);
    EXPECT_EQ(look.outcome.error(), error);
}

// uses-cert: stamp GOLD 113D-CCF9-8038-E214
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

// uses-cert: stamp GOLD FC82-33FE-3095-E3D4
TEST(U3BootLook, ReleasesThePadsBeforeTheBus)
{
    Rig rig;
    static_cast<void>(rig.boot.look());
    EXPECT_EQ(rig.pads.busUp, std::vector<bool>{false});
}

// uses-cert: stamp GOLD 2014-8760-7252-DB46
TEST(U3BootLook, RecoversThePartBeforeItReleasesThePads)
{
    Rig rig;
    static_cast<void>(rig.boot.look());
    EXPECT_EQ(rig.pads.steps, (Calls{"recover", "release"}));
}

// uses-cert: stamp GOLD F8A9-B124-A339-CE00
TEST(U3BootLook, KeepsTheDoSampleOfTheRecovery)
{
    Rig rig;
    const storage::U3Look& look = rig.boot.look();
    ASSERT_TRUE(look.idle);
    EXPECT_EQ(look.idle->pulledDown, core::PinLevel::Low);
    EXPECT_EQ(look.idle->pulledUp, core::PinLevel::High);
}

// uses-cert: stamp GOLD C5F4-AF32-8B0F-A774
TEST(U3BootLook, ARecoveryThatFailsLeavesTheBusClosed)
{
    Rig rig;
    rig.pads.idle = std::unexpected{PlatformError::Driver};
    expectUnread(rig.boot.look(), PlatformError::NotPowered);
    EXPECT_TRUE(rig.host.wires.calls.empty());
}

// uses-cert: stamp GOLD 3D86-2A78-6597-1677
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

// uses-cert: stamp GOLD D891-323C-F062-B36C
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

// uses-cert: stamp GOLD FB12-8D64-CEDD-9BAA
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

// uses-cert: stamp GOLD BA9E-685E-3B9B-D920
TEST(U3BootLook, ABusThatDoesNotOpenIsNotPowered)
{
    Rig rig;
    rig.host.wires.failing = "init";
    expectUnread(rig.boot.look(), PlatformError::NotPowered);
    EXPECT_EQ(rig.host.wires.calls, Calls{"init"});
}

// uses-cert: stamp GOLD 989C-3231-6C5E-9A06
TEST(U3BootLook, PadsThatDoNotReleaseLeaveTheBusClosed)
{
    Rig rig;
    rig.pads.result = std::unexpected{PlatformError::Driver};
    expectUnread(rig.boot.look(), PlatformError::NotPowered);
    EXPECT_TRUE(rig.host.wires.calls.empty());
}

// uses-cert: stamp GOLD F48F-EF4C-C845-3386
TEST(U3BootLook, ADeviceThatIsNotAddedReadsNothing)
{
    Rig rig;
    rig.host.wires.failing =
        "add " + std::to_string(platform::kPinExtFlashCs.value());
    expectUnread(rig.boot.look(), PlatformError::Driver);
    EXPECT_TRUE(rig.host.flash.frames().empty());
}

// uses-cert: stamp GOLD F5BC-83B0-6A57-07C7
TEST(U3BootLook, ADeviceThatStaysOnTheBusAllowsNoHandOver)
{
    Rig rig;
    rig.host.wires.failing = "remove";
    expectUnread(rig.boot.look(), PlatformError::Driver);
}

// uses-cert: stamp GOLD 7928-BE0D-A434-DA29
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
