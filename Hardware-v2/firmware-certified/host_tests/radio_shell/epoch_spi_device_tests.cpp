// uses-cert: stamp-file GOLD 1DA7-25BF-C1E4-27BB
/// @file
/// Host tests of the SPI device that follows the power-ons.

#include <gtest/gtest.h>

#include "fake_analog_state.hpp"
#include "fake_reopenable_spi.hpp"
#include "radio_shell/epoch_spi_device.hpp"

namespace {

// uses-cert: stamp GOLD 6EAA-1D31-857A-79D9
struct Rig {
    // uses-cert: stamp GOLD BC6A-C5AC-4415-051E
    Rig() { analog.on = true; analog.cycles = 1; }

    radio_shell_test::FakeReopenableSpi bus;
    radio_shell_test::SetAnalog analog;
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
