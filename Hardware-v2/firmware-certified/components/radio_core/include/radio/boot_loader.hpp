// uses-cert: stamp-file GOLD 644F-B8CE-FFEE-D0A4
/// @file
/// Boot of the Si4684: reset, patch and application image.
#pragma once

#include <array>
#include <cstdint>

#include "radio/band.hpp"
#include "radio/boot_constants.hpp"
#include "radio/boot_parts.hpp"
#include "radio/boot_state.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_command.hpp"

namespace radio {

/// Brings the chip to the running application of one band. Any failure
/// after the chip was touched leaves it held in reset.
// uses-cert: stamp GOLD E8E9-8ACF-9716-9655
class BootLoader {
public:
    /// The collaborators must outlive the loader.
    BootLoader(const BootPorts& ports,
               const BootImages& images,
               const PowerUpParams& params) noexcept;

    /// Ok once the application of the band runs. Nothing happens when it
    /// already runs. Both images are checked first: ImageMissing or
    /// ImageCorrupt leave the bus and RSTB alone.
    [[nodiscard]] RadioStatus boot(Band band);

    /// Where the boot stands.
    [[nodiscard]] const BootState& state() const noexcept;

    /// Measures of the last successful boot.
    [[nodiscard]] const BootReport& report() const noexcept;

private:
    /// Verifies the patch and the application image of the band.
    [[nodiscard]] RadioStatus checkImages(Band band);

    BootPorts ports_;
    BootImages images_;
    PowerUpParams params_;
    BootState state_;
    BootReport report_;
    std::array<std::uint8_t, kHostLoadChunkBytes> scratch_{};
};

}  // namespace radio
