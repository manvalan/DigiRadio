// uses-cert: stamp-file GOLD 510A-0AE2-8FA6-AF0E
/// @file
/// Port through which the per-board options are read.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/dsp_error.hpp"

namespace dsp {

/// Whether this board gives I2S clocks and data to the ESP32.
enum class Esp32I2s : std::uint8_t { On, Off };

/// Stored options of one board.
// uses-cert: stamp GOLD FF48-8112-EFFB-8BB5
class IBoardOptions {
public:
    /// Lets the concrete store release its resources.
    virtual ~IBoardOptions() = default;

    /// The stored ESP32 I2S option. A missing or unreadable option is an
    /// error: what it means is decided by resolveEspI2s, not by the store.
    [[nodiscard]] virtual std::expected<Esp32I2s, DspError> espI2s()
        const = 0;
};

}  // namespace dsp
