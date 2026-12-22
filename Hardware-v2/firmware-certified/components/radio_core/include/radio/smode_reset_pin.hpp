// uses-cert: stamp-file GOLD 2259-8164-D316-F481
/// @file
/// The reset line of the chip with its boot mode line.
#pragma once

#include "core/pin_level.hpp"
#include "platform/gpio_pin.hpp"

namespace radio {

/// RSTB that first holds SMODE low, which selects SPI, whenever the reset
/// is released: the chip reads SMODE as it leaves reset. It drives the
/// lines without asking the analog side: put it behind a GatedResetPin.
// uses-cert: stamp GOLD 8B3C-7EEC-B4C7-1B3E
class SmodeResetPin final : public platform::IGpioPin {
public:
    /// Both must outlive this one.
    SmodeResetPin(platform::IGpioPin& rstb,
                  platform::IGpioPin& smode) noexcept;

    /// Drives RSTB; a release that cannot set SMODE leaves RSTB alone.
    [[nodiscard]] platform::PlatformStatus setOutput(
        core::PinLevel level) override;

    /// Level of RSTB.
    [[nodiscard]] platform::PlatformResult<core::PinLevel> readLevel()
        const override;

    /// Releases RSTB. SMODE is floated by the analog gate.
    [[nodiscard]] platform::PlatformStatus releaseToHighZ() override;

private:
    platform::IGpioPin& rstb_;
    platform::IGpioPin& smode_;
};

}  // namespace radio
