// uses-cert: stamp-file GOLD D654-F07D-7312-206E
/// @file
/// Port through which the per-board options are read.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "dsp/dsp_error.hpp"

namespace dsp {

/// Whether this board gives I2S clocks and data to the ESP32.
enum class Esp32I2s : std::uint8_t { On, Off };

/// Where the value of a board option came from.
enum class OptionOrigin : std::uint8_t { Read, Absent, ReadError };

/// The option the firmware acts on, and where it came from.
// uses-cert: stamp GOLD AD11-8981-8BF6-1A3A
struct EspI2sSetting {
    /// Value in use.
    Esp32I2s value;
    /// Stored, missing or unreadable.
    OptionOrigin origin;
};

/// What the store answers: the value, no value when the key is absent, or
/// the error of a failed read.
using StoredEspI2s = std::expected<std::optional<Esp32I2s>, DspError>;

/// Stored options of one board. Read only: the firmware never writes them.
// uses-cert: stamp GOLD 748B-92D5-AC86-FAF0
class IBoardOptions {
public:
    /// Lets the concrete store release its resources.
    virtual ~IBoardOptions() = default;

    /// The stored ESP32 I2S option (u8, 1 = off, 0 = on, under the names
    /// of board_option_constants.hpp). What a missing or unreadable option
    /// means is decided by resolveEspI2sSetting, not by the store.
    [[nodiscard]] virtual StoredEspI2s espI2s() const = 0;
};

}  // namespace dsp
