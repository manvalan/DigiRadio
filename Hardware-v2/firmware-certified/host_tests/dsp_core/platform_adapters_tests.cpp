// uses-cert: stamp-file GOLD FBBA-8E8E-965D-E358
/// @file
/// Host tests of the DSP ports over the platform interfaces, run through the
/// platform fakes.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include <gtest/gtest.h>

#include "dsp/dsp_clock.hpp"
#include "dsp/gpio_dsp_pins.hpp"
#include "dsp/platform_errors.hpp"
#include "dsp/rails_analog_power.hpp"
#include "dsp/spi_adau_bus.hpp"
#include "dsp_test_constants.hpp"
#include "platform/explicit_command.hpp"
#include "platform_core/command_key_for_tests.hpp"
#include "platform_core/fake_gpio_pin.hpp"
#include "platform_core/gate_rig.hpp"
#include "platform_core/fake_spi_device.hpp"

namespace {

using dsp::DspError;
using dsp::GpioDspPins;
using dsp::RailsAnalogPower;
using dsp::SpiAdauBus;
using platform::PlatformError;
using platform_test::FakeGpioPin;
using platform_test::FakeSpiDevice;
using namespace dsp::test;

/// Bytes on the wire.
using Bytes = std::vector<std::uint8_t>;

/// Fake SPI device that also records the two lengths of every transfer.
// uses-cert: stamp GOLD 4A91-BF4A-F557-5C3F
class CountingSpi final : public platform::ISpiDevice {
public:
    /// The device that records the bytes and answers.
    // uses-cert: stamp GOLD 10DB-84D8-83B8-7665
    FakeSpiDevice& device() noexcept { return device_; }

    /// Lengths (clocked out, asked for) of every transfer, oldest first.
    // uses-cert: stamp GOLD CAAE-8B56-1929-73DB
    [[nodiscard]] const std::vector<std::array<std::size_t, 2>>& lengths()
        const noexcept
    {
        return lengths_;
    }

    /// Records the lengths and passes the transfer to the fake device.
    // uses-cert: stamp GOLD 8A99-FF3A-211B-D989
    [[nodiscard]] platform::PlatformResult<std::size_t> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override
    {
        lengths_.push_back({out.size(), in.size()});
        return device_.transfer(out, in);
    }

private:
    FakeSpiDevice device_;
    std::vector<std::array<std::size_t, 2>> lengths_;
};

/// Clock that reads what the test set.
// uses-cert: stamp GOLD 6BCC-FDB7-997A-1ED5
class FakeDspClock final : public dsp::IDspClock {
public:
    /// Moves the clock to the given reading.
    // uses-cert: stamp GOLD 9C8B-5BDE-C7CE-5CE1
    void set(std::uint32_t nowMs) noexcept { nowMs_ = nowMs; }

    /// The reading.
    // uses-cert: stamp GOLD 88AA-7C49-CBBB-3267
    [[nodiscard]] std::uint32_t nowMs() const override { return nowMs_; }

private:
    std::uint32_t nowMs_ = 0;
};

/// Bytes of the header of a transfer at kDistinctAddress, then the rest.
// uses-cert: stamp GOLD 9D55-7E48-717B-F333
Bytes framed(std::uint8_t first, std::span<const std::uint8_t> rest)
{
    Bytes frame{first, kDistinctHigh, kDistinctLow};
    frame.insert(frame.end(), rest.begin(), rest.end());
    return frame;
}

}  // namespace

// uses-cert: stamp GOLD F892-6D09-6997-DC0D
TEST(SpiAdauBus, WriteIsHeaderAndDataInOneTransfer)
{
    CountingSpi spi;
    SpiAdauBus bus{spi};
    ASSERT_TRUE(bus.write(kDistinctAddress, kAdapterData).has_value());
    EXPECT_EQ(spi.device().sent(), framed(0, kAdapterData));
    ASSERT_EQ(spi.lengths().size(), 1U);
    EXPECT_EQ(spi.lengths().front().back(), 0U);
}

// uses-cert: stamp GOLD 3082-76BB-8C6C-B674
TEST(SpiAdauBus, ReadDropsTheBytesClockedUnderTheHeader)
{
    CountingSpi spi;
    spi.device().setReply({kAdapterReply.begin(), kAdapterReply.end()});
    SpiAdauBus bus{spi};
    std::array<std::uint8_t, kAdapterData.size()> out{};
    ASSERT_TRUE(bus.read(kDistinctAddress, out).has_value());
    EXPECT_EQ(out, kAdapterData);
    ASSERT_EQ(spi.lengths().size(), 1U);
    EXPECT_EQ(spi.lengths().front().front(), kAdapterReply.size());
    EXPECT_EQ(spi.lengths().front().back(), kAdapterReply.size());
}

// uses-cert: stamp GOLD A5FF-2749-10BE-CDAA
TEST(SpiAdauBus, ReadClocksZerosAfterTheHeader)
{
    CountingSpi spi;
    spi.device().setReply({kAdapterReply.begin(), kAdapterReply.end()});
    SpiAdauBus bus{spi};
    ASSERT_TRUE(bus.write(kDistinctAddress, kAdapterData).has_value());
    std::array<std::uint8_t, kAdapterData.size()> out{};
    ASSERT_TRUE(bus.read(kDistinctAddress, out).has_value());
    const std::array<std::uint8_t, kAdapterData.size()> zeros{};
    const Bytes expected = framed(kReadFirst, zeros);
    const Bytes& sent = spi.device().sent();
    ASSERT_GE(sent.size(), expected.size());
    EXPECT_TRUE(std::equal(expected.rbegin(), expected.rend(), sent.rbegin()));
}

// uses-cert: stamp GOLD EEF8-C6C1-E0A6-8D1D
TEST(SpiAdauBus, LongestWriteIsSent)
{
    CountingSpi spi;
    SpiAdauBus bus{spi};
    const Bytes data(kBlockMaxBytes, kFullByte);
    ASSERT_TRUE(bus.write(kDistinctAddress, data).has_value());
    EXPECT_EQ(spi.device().sent(), framed(0, data));
    EXPECT_EQ(spi.lengths().size(), 1U);
}

// uses-cert: stamp GOLD 7504-F1E8-141A-3353
TEST(SpiAdauBus, OversizeTransfersAreRefusedUnsent)
{
    CountingSpi spi;
    SpiAdauBus bus{spi};
    Bytes data(kBlockMaxBytes + 1);
    const auto written = bus.write(kDistinctAddress, data);
    const auto read = bus.read(kDistinctAddress, data);
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), DspError::BadArgument);
    ASSERT_FALSE(read.has_value());
    EXPECT_EQ(read.error(), DspError::BadArgument);
    EXPECT_TRUE(spi.lengths().empty());
}

// uses-cert: stamp GOLD 252A-21D5-283E-45B5
TEST(SpiAdauBus, ShortReadIsAnSpiErrorAndLeavesTheBuffer)
{
    CountingSpi spi;
    spi.device().setReply({kShortReply.begin(), kShortReply.end()});
    SpiAdauBus bus{spi};
    Bytes out(kAdapterData.size(), kUntouched);
    const auto result = bus.read(kDistinctAddress, out);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), DspError::Spi);
    EXPECT_EQ(out, Bytes(kAdapterData.size(), kUntouched));
}

// uses-cert: stamp GOLD 0A98-67D5-37BD-B1E0
TEST(SpiAdauBus, TimeoutStaysTimeout)
{
    CountingSpi spi;
    SpiAdauBus bus{spi};
    spi.device().failNext(PlatformError::Timeout);
    const auto written = bus.write(kDistinctAddress, kAdapterData);
    spi.device().failNext(PlatformError::Timeout);
    Bytes out(kAdapterData.size());
    const auto read = bus.read(kDistinctAddress, out);
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), DspError::Timeout);
    ASSERT_FALSE(read.has_value());
    EXPECT_EQ(read.error(), DspError::Timeout);
}

// uses-cert: stamp GOLD C98B-A424-FF2D-AF59
TEST(PlatformErrors, MapToTheDspCauses)
{
    EXPECT_EQ(dsp::toDspError(PlatformError::Timeout), DspError::Timeout);
    EXPECT_EQ(dsp::toDspError(PlatformError::WriteProtected), DspError::Spi);
    EXPECT_EQ(dsp::toDspError(PlatformError::NotPowered),
              DspError::NotPowered);
    EXPECT_EQ(dsp::toDspError(PlatformError::Nack), DspError::Spi);
    EXPECT_EQ(dsp::toDspError(PlatformError::Busy), DspError::Spi);
    EXPECT_EQ(dsp::toDspError(PlatformError::BadArgument), DspError::Spi);
    EXPECT_EQ(dsp::toDspError(PlatformError::Driver), DspError::Spi);
}

// uses-cert: stamp GOLD 61A2-8E6E-DDAE-6622
TEST(GpioDspPins, DriveTheirOwnLineToTheRightLevel)
{
    FakeGpioPin reset;
    FakeGpioPin selfBoot;
    GpioDspPins pins{reset, selfBoot};
    ASSERT_TRUE(pins.holdSelfBootLow().has_value());
    EXPECT_EQ(selfBoot.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(selfBoot.outputLevel(), core::PinLevel::Low);
    EXPECT_TRUE(reset.calls().empty());
    ASSERT_TRUE(pins.holdReset().has_value());
    EXPECT_EQ(reset.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(reset.outputLevel(), core::PinLevel::Low);
    ASSERT_TRUE(pins.releaseReset().has_value());
    EXPECT_EQ(reset.outputLevel(), core::PinLevel::High);
    EXPECT_EQ(selfBoot.calls().size(), 1U);
}

/// After the start SELFBOOT floats and the board pull-up takes it.
// uses-cert: stamp GOLD 9DB1-3796-C705-4EF5
TEST(GpioDspPins, ReleasesSelfBootOnly)
{
    FakeGpioPin reset;
    FakeGpioPin selfBoot;
    GpioDspPins pins{reset, selfBoot};
    ASSERT_TRUE(pins.holdSelfBootLow().has_value());
    ASSERT_TRUE(pins.releaseSelfBoot().has_value());
    EXPECT_EQ(selfBoot.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_TRUE(reset.calls().empty());
}

/// Both lines end floating: input with no pull.
// uses-cert: stamp GOLD 45EE-7385-BFEE-EF29
TEST(GpioDspPins, ReleasesBothLines)
{
    FakeGpioPin reset;
    FakeGpioPin selfBoot;
    GpioDspPins pins{reset, selfBoot};
    ASSERT_TRUE(pins.holdSelfBootLow().has_value());
    ASSERT_TRUE(pins.releaseReset().has_value());
    ASSERT_TRUE(pins.releaseAll().has_value());
    EXPECT_EQ(reset.state(), FakeGpioPin::PinState::HighZ);
    EXPECT_EQ(selfBoot.state(), FakeGpioPin::PinState::HighZ);
}

/// A failing line never stops the release of the other one.
// uses-cert: stamp GOLD A3A2-0756-ECCA-738C
TEST(GpioDspPins, ReleaseAllTriesBothLines)
{
    FakeGpioPin reset;
    FakeGpioPin selfBoot;
    GpioDspPins pins{reset, selfBoot};
    ASSERT_TRUE(pins.holdSelfBootLow().has_value());
    reset.failNext(PlatformError::Timeout);
    const auto released = pins.releaseAll();
    ASSERT_FALSE(released.has_value());
    EXPECT_EQ(released.error(), DspError::Timeout);
    EXPECT_EQ(selfBoot.state(), FakeGpioPin::PinState::HighZ);
    selfBoot.failNext(PlatformError::Driver);
    const auto second = pins.releaseAll();
    ASSERT_FALSE(second.has_value());
    EXPECT_EQ(second.error(), DspError::Spi);
}

// uses-cert: stamp GOLD A0AD-7F59-13F9-9FC9
TEST(GpioDspPins, PinErrorsAreReported)
{
    FakeGpioPin reset;
    FakeGpioPin selfBoot;
    GpioDspPins pins{reset, selfBoot};
    reset.failNext(PlatformError::Timeout);
    const auto held = pins.holdReset();
    selfBoot.failNext(PlatformError::Driver);
    const auto low = pins.holdSelfBootLow();
    ASSERT_FALSE(held.has_value());
    EXPECT_EQ(held.error(), DspError::Timeout);
    ASSERT_FALSE(low.has_value());
    EXPECT_EQ(low.error(), DspError::Spi);
}

// uses-cert: stamp GOLD E2E3-7DF7-E4B2-AC3E
TEST(RailsAnalogPower, OnOnlyOnceTheSupplyHasSettled)
{
    platform_test::FakePowerDomain domain;
    FakeDspClock clock;
    const RailsAnalogPower power{domain.rails, clock};
    clock.set(kAnalogOnMs);
    EXPECT_FALSE(power.analogOn());
    const platform::ExplicitCommand command =
        platform::CommandAuthority::fromCommand(
            platform_test::CommandKeyForTests::make(),
            platform::CommandSource::Http);
    ASSERT_TRUE(
        domain.gate.enableAnalog(command, kAnalogOnMs).has_value());
    clock.set(kAnalogOnMs + kAnalogSettleWaitMs - 1);
    EXPECT_FALSE(power.analogOn());
    clock.set(kAnalogOnMs + kAnalogSettleWaitMs);
    EXPECT_TRUE(power.analogOn());
}

// uses-cert: stamp GOLD AC63-A032-341C-1904
TEST(RailsAnalogPower, NeverSwitchesTheSupply)
{
    FakeGpioPin enable;
    platform::PowerRails rails{enable};
    FakeDspClock clock;
    const RailsAnalogPower power{rails, clock};
    clock.set(kAnalogOnMs);
    EXPECT_FALSE(power.analogOn());
    EXPECT_FALSE(rails.analogEnabled());
    EXPECT_TRUE(enable.calls().empty());
}
