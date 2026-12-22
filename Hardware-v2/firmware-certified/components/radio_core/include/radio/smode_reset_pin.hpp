// uses-cert: stamp-file GOLD 57A2-4D25-2DDA-E5A9
/// @file
/// The reset line of the chip with its boot mode line.
#pragma once

#include <cstdint>

#include "platform/gpio_pin.hpp"

namespace radio {

/// RSTB that first holds SMODE low, which selects SPI, whenever the reset
/// is released: the chip reads SMODE as it leaves reset. It drives the
/// lines without asking the analog side: put it behind a GatedResetPin.
// uses-cert: stamp GOLD 0170-1576-8588-1561
class SmodeResetPin final : public platform::IGpioPin {
public:
    /// Both must outlive this one.
    SmodeResetPin(platform::IGpioPin& rstb,
                  platform::IGpioPin& smode) noexcept;

    /// Drives RSTB; a release that cannot set SMODE leaves RSTB alone.
    [[nodiscard]] platform::PlatformStatus setOutput(
        std::uint8_t level) override;

    /// Level of RSTB.
    [[nodiscard]] platform::PlatformResult<std::uint8_t> readLevel()
        const override;

    /// Releases RSTB. SMODE is floated by the analog gate.
    [[nodiscard]] platform::PlatformStatus releaseToHighZ() override;

private:
    platform::IGpioPin& rstb_;
    platform::IGpioPin& smode_;
};

}  // namespace radio
