// uses-cert: stamp-file GOLD C17A-27D2-D9E8-D963
/// @file
/// Access to the 16-bit registers of the MAX17048.
#pragma once

#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"
#include "power/max17048_registers.hpp"

namespace power {

/// Moves register words from the gauge. A bus failure keeps its own error;
/// a short answer fails with Driver.
// uses-cert: stamp GOLD 344D-A168-A752-BD41
class Max17048RegisterIo {
public:
    /// Uses the bus without talking to the gauge yet.
    // uses-cert: stamp GOLD 7662-CD32-2F17-1A78
    explicit Max17048RegisterIo(platform::II2cBus& bus) noexcept : bus_{bus}
    {
    }

    /// Asks the gauge address whether it answers.
    [[nodiscard]] platform::PlatformStatus probe();

    /// Value of a register, high byte first on the wire.
    [[nodiscard]] platform::PlatformResult<GaugeWord> read(GaugeRegister reg);

private:
    platform::II2cBus& bus_;
};

}  // namespace power
