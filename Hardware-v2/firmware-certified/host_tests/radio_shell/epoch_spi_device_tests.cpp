// uses-cert: stamp-file GOLD 4062-C787-314A-A9D0
/// @file
/// Host tests of the SPI device that follows the power-ons.

#include <gtest/gtest.h>

#include "fake_reopenable_spi.hpp"
#include "radio_shell/epoch_spi_device.hpp"

namespace {

/// The analog side as the test sets it.
// uses-cert: stamp GOLD 4AB2-BC5E-48A4-9B65
class SetAnalog final : public radio::IAnalogState {
public:
    // uses-cert: stamp GOLD D93A-0B14-726B-715F
    [[nodiscard]] bool analogOn() const override { return true; }

    // uses-cert: stamp GOLD B7AE-5187-C0E4-F2B1
    [[nodiscard]] std::uint32_t powerCycles() const override
    {
        return cycles;
    }

    std::uint32_t cycles = 1;
};

// uses-cert: stamp GOLD 544C-1947-03BA-F737
struct Rig {
    radio_shell_test::FakeReopenableSpi bus;
    SetAnalog analog;
    radio_shell::EpochSpiDevice device{bus, analog};

    // uses-cert: stamp GOLD 3524-D365-AD1C-53B7
    [[nodiscard]] bool send()
    {
        return device.transfer(frame, {}).has_value();
    }

    std::array<std::uint8_t, 1> frame{};
};

}  // namespace

/// The bus is set up at the first transfer, not before.
// uses-cert: stamp GOLD EC0D-E154-2D75-3ABA
TEST(EpochSpiDevice, OpensAtTheFirstTransferOnly)
{
    Rig rig;
    EXPECT_EQ(rig.bus.reopened, 0);
    EXPECT_TRUE(rig.send());
    EXPECT_TRUE(rig.send());
    EXPECT_EQ(rig.bus.reopened, 1);
}

/// A new power-on found the pins floated.
// uses-cert: stamp GOLD C47D-30C7-658B-C80F
TEST(EpochSpiDevice, ReopensAfterANewPowerOn)
{
    Rig rig;
    EXPECT_TRUE(rig.send());
    ++rig.analog.cycles;
    EXPECT_TRUE(rig.send());
    EXPECT_EQ(rig.bus.reopened, 2);
}

/// A bus that cannot be set up moves no byte and is tried again.
// uses-cert: stamp GOLD 64E0-B543-94C8-92D1
TEST(EpochSpiDevice, AFailedOpeningIsRetried)
{
    Rig rig;
    rig.bus.fault = platform::PlatformError::Driver;
    EXPECT_FALSE(rig.send());
    EXPECT_EQ(rig.bus.transfers, 0);
    rig.bus.fault.reset();
    EXPECT_TRUE(rig.send());
    EXPECT_EQ(rig.bus.reopened, 1);
}
