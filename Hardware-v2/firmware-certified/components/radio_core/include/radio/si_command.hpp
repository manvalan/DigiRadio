// uses-cert: stamp-file GOLD 35E4-57A6-1F2F-A2CC
/// @file
/// Bytes of the Si4684 commands, built without touching any bus.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "radio/crystal_types.hpp"
#include "radio/property.hpp"
#include "radio/radio_constants.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// One command ready to send: its bytes and how many of them count.
// uses-cert: stamp GOLD 15AF-001B-6437-B09F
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
[[nodiscard]] SiCommand setProperty(const Property& property) noexcept;

/// Header of a host load that carries payloadBytes of firmware. The
/// payload follows the header in the same transfer. Refuses an empty
/// payload and one above kMaxHostLoadPayload.
[[nodiscard]] RadioResult<SiCommand> hostLoadHeader(
    core::Size<core::bytes> payloadBytes) noexcept;

}  // namespace radio
