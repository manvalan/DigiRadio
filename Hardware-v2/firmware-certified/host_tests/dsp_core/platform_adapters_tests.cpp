// uses-cert: stamp-file GOLD 6ABD-BFFA-0FA6-4BC9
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

#include "../instant_at.hpp"

#include "dsp/dsp_clock.hpp"
#include "dsp/gpio_dsp_pins.hpp"
#include "dsp/platform_errors.hpp"
#include "dsp/rails_analog_power.hpp"
#include "dsp/spi_adau_bus.hpp"
#include "dsp_test_constants.hpp"
#include "fakes.hpp"
#include "platform/byte_count.hpp"
#include "platform/explicit_command.hpp"
#include "platform_core/command_key_for_tests.hpp"
#include "platform_core/fake_gpio_pin.hpp"
#include "platform_core/gate_rig.hpp"
#include "platform_core/fake_spi_device.hpp"

namespace {

using dsp::DspError;
using dsp::fakes::FakeDspClock;
using dsp::GpioDspPins;
using dsp::RailsAnalogPower;
using dsp::SpiAdauBus;
using platform::PlatformError;
using platform_test::FakeGpioPin;
using platform_test::FakeSpiDevice;

using namespace dsp::test;

constexpr auto kAnalogOnAt =
    test_time::at(core::Delay<core::ms>{kAnalogOnMs});

/// Bytes on the wire.
using Bytes = std::vector<std::uint8_t>;

/// Fake SPI device that also records the two lengths of every transfer.
// uses-cert: stamp GOLD F004-94C3-382F-9192
class CountingSpi final : public platform::ISpiDevice {
public:
    /// The device that records the bytes and answers.
    // uses-cert: stamp GOLD 2E69-F134-452A-B3C9
    FakeSpiDevice& device() noexcept { return device_; }

    /// Lengths (clocked out, asked for) of every transfer, oldest first.
    // uses-cert: stamp GOLD 4902-A1E0-3BCC-15B1
    [[nodiscard]] const std::vector<std::array<std::size_t, 2>>& lengths()
        const noexcept
    {
        return lengths_;
    }

    /// Records the lengths and passes the transfer to the fake device.
    // uses-cert: stamp GOLD A322-C63E-D8B2-F4DF
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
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

/// Bytes of the header of a transfer at kDistinctAddress, then the rest.
// uses-cert: stamp GOLD 8811-FC2C-2CB8-8D35
Bytes framed(std::uint8_t first, std::span<const std::uint8_t> rest)
{
    Bytes frame{first, kDistinctHigh, kDistinctLow};
    frame.insert(frame.end(), rest.begin(), rest.end());
    return frame;
}

}  // namespace

// uses-cert: stamp GOLD B063-A000-75F9-B984
TEST(SpiAdauBus, WriteIsHeaderAndDataInOneTransfer)
{
    CountingSpi spi;
    SpiAdauBus bus{spi};
    ASSERT_TRUE(bus.write(kDistinctAddress, kAdapterData).has_value());
    EXPECT_EQ(spi.device().sent(), framed(0, kAdapterData));
    ASSERT_EQ(spi.lengths().size(), 1U);
    EXPECT_EQ(spi.lengths().front().back(), 0U);
}

// uses-cert: stamp GOLD 4541-D698-1DFC-18E0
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

// uses-cert: stamp GOLD 50AA-DFB4-351A-3612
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

// uses-cert: stamp GOLD 3983-2314-D1E4-D3D1
TEST(SpiAdauBus, LongestWriteIsSent)
{
    CountingSpi spi;
    SpiAdauBus bus{spi};
    const Bytes data(kBlockMaxBytes, kFullByte);
    ASSERT_TRUE(bus.write(kDistinctAddress, data).has_value());
    EXPECT_EQ(spi.device().sent(), framed(0, data));
    EXPECT_EQ(spi.lengths().size(), 1U);
}

// uses-cert: stamp GOLD 04D4-55C3-C549-EDD6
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

// uses-cert: stamp GOLD D358-425C-B2FE-61CE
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

// uses-cert: stamp GOLD F540-802F-6153-0068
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

// uses-cert: stamp GOLD 65E2-97A4-76E2-59AD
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

// uses-cert: stamp GOLD A8A9-4AFC-84B7-74FF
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
// uses-cert: stamp GOLD CAD1-5C09-18DE-3AA5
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
// uses-cert: stamp GOLD DAF0-B360-36CF-9AD0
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
// uses-cert: stamp GOLD A09F-3356-31A5-6413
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

// uses-cert: stamp GOLD 93E8-62A4-BFEB-528E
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

// uses-cert: stamp GOLD 19DD-A1B3-0DC0-6FD1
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
        domain.gate.enableAnalog(command, kAnalogOnAt).has_value());
    clock.set(kAnalogOnMs + kAnalogSettleWaitMs - 1);
    EXPECT_FALSE(power.analogOn());
    clock.set(kAnalogOnMs + kAnalogSettleWaitMs);
    EXPECT_TRUE(power.analogOn());
}

// uses-cert: stamp GOLD 2D71-D95A-6E11-8A48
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
