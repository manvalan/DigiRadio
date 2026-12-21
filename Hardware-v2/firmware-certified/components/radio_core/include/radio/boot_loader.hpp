// uses-cert: stamp-file GOLD D8DD-8383-F757-85CC
/// @file
/// Boot of the Si4684: reset, patch and application image.
#pragma once

#include <array>
#include <cstdint>

#include "radio/band.hpp"
#include "radio/boot_constants.hpp"
#include "radio/boot_parts.hpp"
#include "radio/boot_state.hpp"
#include "radio/boot_status.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_command.hpp"

namespace radio {

class BootSequence;

/// Brings the chip to the running application of one band. Any failure
/// after the chip was touched leaves it held in reset.
// uses-cert: stamp GOLD 99DC-F38D-63B3-B0E6
class BootLoader : public IBootStatus {
public:
    /// The collaborators must outlive the loader.
    BootLoader(const BootPorts& ports,
               const BootImages& images,
               const PowerUpParams& params) noexcept;

    /// Ok once the application of the band runs. Nothing happens when it
    /// already runs. Both images are checked first: ImageMissing or
    /// ImageCorrupt leave the bus and RSTB alone, and a chip that runs
    /// stays booted. Any later failure drives RSTB low and leaves the
    /// state Failed: ChipMute, CommandRejected, Timeout, Gpio, Bus,
    /// BadReply, NotBooted (bootloader still running) or WrongBand.
    [[nodiscard]] RadioStatus boot(Band band);

    /// Holds the chip in reset and forgets the boot: state Off. Uses no
    /// bus. Gpio when the line cannot be driven; the state is Off anyway.
    [[nodiscard]] RadioStatus shutdown();

    /// Where the boot stands.
    [[nodiscard]] BootState state() const noexcept override;

    /// Measures of the last successful boot.
    [[nodiscard]] const BootReport& report() const noexcept;

private:
    /// Verifies the patch and the application image of the band.
    [[nodiscard]] RadioStatus checkImages(Band band);

    /// Records a bad image; a chip that runs keeps its state.
    void refuse(RadioError error) noexcept;

    /// Records the result of a boot; a failed one holds the chip in reset.
    void conclude(Band band, const RadioStatus& outcome);

    /// Runs the boot sequence on the chip and measures it.
    [[nodiscard]] RadioStatus run(Band band);

    /// Keeps the part information of the chip.
    [[nodiscard]] RadioStatus identify(BootSequence& steps);

    /// Loads the patch, waits, loads the application.
    [[nodiscard]] RadioStatus loadFirmware(BootSequence& steps, Band band);

    BootPorts ports_;
    BootImages images_;
    PowerUpParams params_;
    BootState state_;
    BootReport report_;
    std::array<std::uint8_t, kHostLoadChunkBytes> scratch_{};
};

}  // namespace radio
