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
class U3Host final : public platform::ISpiHostApi {
public:
    [[nodiscard]] platform::PlatformStatus initialize(
        const platform::SpiBusSetup& setup) override
    {
        return wires.initialize(setup);
    }

    [[nodiscard]] platform::PlatformStatus release() override
    {
        return wires.release();
    }

    [[nodiscard]] platform::PlatformResult<platform::SpiHandleId> addDevice(
        const platform::SpiDeviceConfig& config) override
    {
        return wires.addDevice(config);
    }

    [[nodiscard]] platform::PlatformStatus removeDevice(
        platform::SpiHandleId device) override
    {
        return wires.removeDevice(device);
    }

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
class FakePads final : public storage::IU3Pads {
public:
    explicit FakePads(const U3Host& host) : host_{host} {}

    [[nodiscard]] platform::PlatformStatus release() override
    {
        busUp.push_back(host_.wires.up);
        return result;
    }

    std::vector<bool> busUp;
    platform::PlatformStatus result{};

private:
    const U3Host& host_;
};

/// esp_flash that notes what is on SPI3 when it takes U3.
class FakeEspFlash final : public storage_shell::IEspFlashApi {
public:
    explicit FakeEspFlash(const U3Host& host) : host_{host} {}

    [[nodiscard]] platform::PlatformStatus add(
        core::Frequency<core::Hz> /*clock*/) override
    {
        rawDevices.push_back(host_.wires.devices.size());
        busUp = host_.wires.up;
        return {};
    }

    [[nodiscard]] platform::PlatformStatus init() override { return {}; }

    [[nodiscard]] platform::PlatformResult<storage::JedecId> readId() override
    {
        return storage_test::kProbed;
    }

    [[nodiscard]] platform::PlatformResult<storage::PartitionHandle>
    registerPartition(const core::FlashRegion& /*region*/,
                      const storage::PartitionLabel& /*label*/) override
    {
        return storage::PartitionHandle::make(&storage_test::kProbed);
    }

    void remove() override {}

    std::vector<std::size_t> rawDevices;
    bool busUp = false;

private:
    const U3Host& host_;
};

/// The look over fakes.
struct Rig {
    U3Host host;
    FakePads pads{host};
    storage_test::FakeTime time;
    storage::U3BootLook boot{{host, pads, time, time}};
};

/// Expects a look that nothing may be attached after.
void expectUnread(const storage::U3Look& look, PlatformError error)
{
    EXPECT_EQ(look.probe.status(), ProbeStatus::ReadFailed);
    EXPECT_FALSE(look.identity.readId);
    ASSERT_FALSE(look.outcome);
    EXPECT_EQ(look.outcome.error(), error);
}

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

TEST(U3BootLook, ReleasesThePadsBeforeTheBus)
{
    Rig rig;
    static_cast<void>(rig.boot.look());
    EXPECT_EQ(rig.pads.busUp, std::vector<bool>{false});
}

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

TEST(U3BootLook, ABusThatDoesNotOpenIsNotPowered)
{
    Rig rig;
    rig.host.wires.failing = "init";
    expectUnread(rig.boot.look(), PlatformError::NotPowered);
    EXPECT_EQ(rig.host.wires.calls, Calls{"init"});
}

TEST(U3BootLook, PadsThatDoNotReleaseLeaveTheBusClosed)
{
    Rig rig;
    rig.pads.result = std::unexpected{PlatformError::Driver};
    expectUnread(rig.boot.look(), PlatformError::NotPowered);
    EXPECT_TRUE(rig.host.wires.calls.empty());
}

TEST(U3BootLook, ADeviceThatIsNotAddedReadsNothing)
{
    Rig rig;
    rig.host.wires.failing =
        "add " + std::to_string(platform::kPinExtFlashCs.value());
    expectUnread(rig.boot.look(), PlatformError::Driver);
    EXPECT_TRUE(rig.host.flash.frames().empty());
}

TEST(U3BootLook, ADeviceThatStaysOnTheBusAllowsNoHandOver)
{
    Rig rig;
    rig.host.wires.failing = "remove";
    expectUnread(rig.boot.look(), PlatformError::Driver);
}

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
