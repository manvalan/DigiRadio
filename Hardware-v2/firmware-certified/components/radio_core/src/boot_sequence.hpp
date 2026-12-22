// uses-cert: stamp-file GOLD B10C-880C-5BFD-C93C
/// @file
/// The steps of one boot, in the order of the legacy driver.
#pragma once

#include <cstdint>
#include <optional>
#include <span>

#include "radio/boot_deadline.hpp"
#include "radio/boot_parts.hpp"
#include "radio/running_application.hpp"
#include "radio/si_command.hpp"

namespace radio {

/// One attempt to boot: every step is checked against the boot limit.
// uses-cert: stamp GOLD 64D2-1B0F-3C03-C439
class BootSequence {
public:
    /// Both must outlive the sequence.
    BootSequence(const BootPorts& ports,
                 const BootDeadline& deadline) noexcept;

    /// RSTB low, 5 ms, high, 20 ms.
    [[nodiscard]] RadioStatus reset();

    /// POWER_UP, then the wait that follows it.
    [[nodiscard]] RadioStatus powerUp(const PowerUpParams& params);

    /// GET_PART_INFO. Empty when the chip does not answer it: only a mute
    /// chip is an error.
    [[nodiscard]] RadioResult<std::optional<PartInfo>> identify();

    /// LOAD_INIT, then the host load of an image through scratch.
    [[nodiscard]] RadioStatus load(const IImageSource& image,
                                   std::span<std::uint8_t> scratch);

    /// Waits between the patch and the application.
    void settlePatch();

    /// BOOT, then GET_SYS_STATE: the application of the band must run.
    [[nodiscard]] RadioResult<RunningApplication> start(Band band);

private:
    /// Sends one command and checks the boot limit.
    [[nodiscard]] RadioStatus command(const SiCommand& command);

    /// Asks which firmware runs and compares it with the band.
    [[nodiscard]] RadioResult<RunningApplication> checkRunning(Band band);

    /// Sends GET_PART_INFO and reads its answer.
    [[nodiscard]] RadioResult<PartInfo> askPartInfo();

    /// Writes the RSTB level, Gpio on failure.
    [[nodiscard]] RadioStatus driveRstb(core::PinLevel level);

    const BootPorts& ports_;
    const BootDeadline& deadline_;
};

}  // namespace radio
