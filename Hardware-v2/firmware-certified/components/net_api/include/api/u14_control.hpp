// uses-cert: stamp-file GOLD 59EC-CC6E-B9AE-59F3
/// @file
/// The self boot EEPROM of the DSP as the HTTP layer sees it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>

#include "api/port_failure.hpp"
#include "core/ids.hpp"
#include "core/point.hpp"
#include "platform/explicit_command.hpp"

namespace api {

/// What the last complete read proved about the EEPROM.
enum class U14Verdict : std::uint8_t {
    NotVerified,
    Same,
    Different,
    Blank,
    Unreadable,
};

/// What happens now.
enum class U14Work : std::uint8_t { Idle, Preparing, Reading };

/// Why the last operation did not finish.
enum class U14Reason : std::uint8_t {
    Bus,
    WrongSignature,
    BadStatus,
    BadImage,
    BadAddress,
    WriterStart,
    AnalogOff,
    UpdateRunning,
    BridgeActive,
    Busy,
    WrongSource,
};

/// What is known of the EEPROM.
// uses-cert: stamp GOLD FFA4-32EA-5FD1-8CB8
struct U14View {
    /// Verdict of the last complete read.
    U14Verdict state = U14Verdict::NotVerified;
    /// What happens now.
    U14Work phase = U14Work::Idle;
    /// Why the last operation did not finish.
    std::optional<U14Reason> reason{};
    /// Signature of the last finished read.
    std::optional<std::byte> signature{};
    /// CRC-32 of the whole content read.
    std::optional<core::Crc32> observed{};
    /// Share of the content read.
    core::Ratio<core::percent> done{0};
    /// When the last operation ended, since boot.
    std::optional<core::Instant<core::ms>> checkedAt{};
};

/// The EEPROM check. It never writes the EEPROM.
// uses-cert: stamp GOLD 01B3-7500-8D80-E309
class IU14Control {
public:
    /// Lets the concrete control release its resources.
    virtual ~IU14Control() = default;

    /// What is known; it starts nothing and sends nothing to the chip.
    [[nodiscard]] virtual std::expected<U14View, PortFailure>
    status() const = 0;

    /// Accepts one read on a person's command; it goes on after the answer
    /// and stops the audio until it ends.
    [[nodiscard]] virtual std::expected<void, PortFailure> read(
        const platform::ExplicitCommand& command) = 0;
};

}  // namespace api
