// uses-cert: stamp-file GOLD 4C8C-7F51-455C-3A28
/// @file
/// The pads of U3 driven by hand. Compiled for the target only.
#pragma once

#include "storage/u3_bit_bang.hpp"

namespace storage_shell {

/// GPIO52-55 through the GPIO driver, timed with the ROM wait.
// uses-cert: stamp GOLD B18E-F176-214E-231A
class IdfU3BitBang final : public storage::IU3BitBang {
public:
    /// Takes the four pads.
    [[nodiscard]] platform::PlatformStatus claim() override;
    /// Drives GPIO52.
    void setCs(core::PinLevel level) override;
    /// Makes GPIO55 an output.
    void driveMiso(core::PinLevel level) override;
    /// Makes GPIO55 an input again.
    void releaseMiso() override;
    /// Shifts a byte out on GPIO53 and GPIO54.
    void clockOut(std::uint8_t byte) override;
    /// Sets the pull of GPIO55.
    void pullMiso(storage::MisoPull pull) override;
    /// Reads GPIO55.
    [[nodiscard]] core::PinLevel readMiso() override;
    /// Spins in the ROM.
    void delay(core::Delay<core::us> time) override;
};

}  // namespace storage_shell
