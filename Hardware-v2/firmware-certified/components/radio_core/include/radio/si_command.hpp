// uses-cert: stamp-file GOLD BFA3-827F-C3EE-0AEA
/// @file
/// Bytes of the Si4684 commands, built without touching any bus.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "radio/radio_constants.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// One command ready to send: its bytes and how many of them count.
// uses-cert: stamp GOLD B099-B72C-ECBB-0C59
class SiCommand {
public:
    /// Empty command.
    SiCommand() = default;

    /// Bytes to send, in order.
    [[nodiscard]] std::span<const std::uint8_t> bytes() const noexcept;

    /// Appends one byte to the command. The command has room for
    /// kMaxCommandBytes: the builders never exceed it.
    void append(std::uint8_t value) noexcept;

private:
    std::array<std::uint8_t, kMaxCommandBytes> data_{};
    std::size_t size_ = 0;
};

/// Crystal data that POWER_UP needs.
// uses-cert: stamp GOLD 8DFB-D349-BFAE-6249
struct PowerUpParams {
    /// Bias current setting of the crystal oscillator.
    std::uint8_t ibias;
    /// Crystal frequency in Hz.
    std::uint32_t xtalHz;
    /// Trim capacitor setting of the crystal.
    std::uint8_t ctun;
};

/// POWER_UP with the crystal clock of the board.
[[nodiscard]] SiCommand powerUp(const PowerUpParams& params) noexcept;

/// LOAD_INIT: prepares the chip for a host load.
[[nodiscard]] SiCommand loadInit() noexcept;

/// BOOT: starts the firmware that was loaded.
[[nodiscard]] SiCommand boot() noexcept;

/// GET_PART_INFO: asks which chip and ROM this is.
[[nodiscard]] SiCommand getPartInfo() noexcept;

/// GET_SYS_STATE: asks which firmware runs now.
[[nodiscard]] SiCommand getSysState() noexcept;

/// SET_PROPERTY: sets one property of the running firmware.
[[nodiscard]] SiCommand setProperty(std::uint16_t id,
                                    std::uint16_t value) noexcept;

/// Header of a host load that carries payloadBytes of firmware. The
/// payload follows the header in the same transfer. Refuses an empty
/// payload and one above kMaxHostLoadPayload.
[[nodiscard]] RadioResult<SiCommand> hostLoadHeader(
    std::size_t payloadBytes) noexcept;

}  // namespace radio
