// uses-cert: stamp-file GOLD 8A8D-6A92-1E36-31EC
/// @file
/// Port that reads from the chip whether the DSP core runs.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "dsp/dsp_error.hpp"

namespace dsp {

/// Content of CORE_STATUS as read. A type of its own until
/// core::RegisterValue exists.
enum class CoreStatusWord : std::uint16_t {};

/// Reads the core status. It uses the SPI bus, so only the task that owns
/// the bus may ask.
// uses-cert: stamp GOLD 91C1-CCC1-D4D1-2BEF
class ICoreProbe {
public:
    /// Lets the concrete probe release its resources.
    virtual ~ICoreProbe() = default;

    /// The word read, only when the chip says that the core runs; else why
    /// it cannot be said.
    [[nodiscard]] virtual std::expected<CoreStatusWord, DspError>
    check() const = 0;

    /// The word of the last check, good or bad; empty before the first one
    /// and after one that the bus failed.
    [[nodiscard]] virtual std::optional<CoreStatusWord> lastRead() const = 0;
};

/// The guard of every command: CoreNotRunning unless the core runs.
// uses-cert: stamp GOLD 84F2-B856-3E67-26A4
[[nodiscard]] inline std::expected<void, DspError> requireRunning(
    const ICoreProbe& probe)
{
    if (!probe.check()) {
        return std::unexpected(DspError::CoreNotRunning);
    }
    return {};
}

}  // namespace dsp
