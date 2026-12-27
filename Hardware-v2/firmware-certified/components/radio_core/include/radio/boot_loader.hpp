// uses-cert: stamp-file GOLD 2182-6965-76B3-A72B
/// @file
/// Boot of the Si4684: reset, patch, application image and its
/// configuration.
#pragma once

#include <array>
#include <cstdint>

#include "radio/band.hpp"
#include "radio/boot_constants.hpp"
#include "radio/boot_parts.hpp"
#include "radio/boot_state.hpp"
#include "radio/boot_status.hpp"
#include "radio/power_up_source.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_command.hpp"

namespace radio {

class BootDeadline;
class BootSequence;
class RunningApplication;

/// Brings the chip to the running application of one band. Any failure
/// after the chip was touched leaves it held in reset.
// uses-cert: stamp GOLD 34ED-8C83-7637-93DE
class BootLoader : public IBootStatus {
public:
    /// The collaborators must outlive the loader. The source is asked for
    /// the crystal values at every boot.
    BootLoader(const BootPorts& ports,
               const BootImages& images,
               const IPowerUpSource& source) noexcept;

    /// Ok once the application of the band runs and is configured.
    /// Nothing happens when it already is. Both images are checked first:
    /// ImageMissing or ImageCorrupt leave the bus and RSTB alone, and a
    /// chip that runs stays booted. Any later failure drives RSTB low and
    /// leaves the state Failed: ChipMute, CommandRejected, Timeout, Gpio,
    /// Bus, BadReply, NotBooted (bootloader still running) or WrongBand.
    /// A failed run is run once more when the fallback of the ports says
    /// the values of POWER_UP changed.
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

    /// Configures the running application and keeps what it refused.
    [[nodiscard]] RadioStatus configure(const RunningApplication& running,
                                        const BootDeadline& deadline);

    BootPorts ports_;
    BootImages images_;
    const IPowerUpSource& source_;
    BootState state_;
    BootReport report_;
    std::array<std::uint8_t, kHostLoadChunkBytes> scratch_{};
};

}  // namespace radio
