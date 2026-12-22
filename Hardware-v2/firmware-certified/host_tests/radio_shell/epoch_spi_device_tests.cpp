// uses-cert: stamp-file GOLD 7A8C-EC3D-6977-C610
/// @file
/// Host tests of the SPI device that follows the power-ons.

#include <gtest/gtest.h>

#include "fake_analog_state.hpp"
#include "fake_reopenable_spi.hpp"
#include "radio_shell/epoch_spi_device.hpp"

namespace {

// uses-cert: stamp GOLD 4F4A-A2D8-BCC7-152D
struct Rig {
    // uses-cert: stamp GOLD 4835-4A8A-DBB0-ABB8
    Rig()
    {
        analog.on = true;
        analog.cycles = core::PowerEpoch::first().next();
    }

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
// uses-cert: stamp GOLD F848-7B54-C3FB-3D32
TEST(EpochSpiDevice, ReopensAfterANewPowerOn)
{
    Rig rig;
    EXPECT_TRUE(rig.send());
    rig.analog.cycles = rig.analog.cycles.next();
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
