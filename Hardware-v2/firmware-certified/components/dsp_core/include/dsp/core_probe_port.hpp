// uses-cert: stamp-file GOLD 8F63-3B34-B7DB-D5D3
/// @file
/// Port that reads from the chip whether the DSP core runs.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/dsp_error.hpp"

namespace dsp {

/// Content of CORE_STATUS, only given for a core that runs. A type of its
/// own until core::RegisterValue exists.
enum class CoreStatusWord : std::uint16_t {};

/// Reads the core status. It uses the SPI bus, so only the task that owns
/// the bus may ask.
// uses-cert: stamp GOLD 98EC-5CAE-F7E2-61BB
class ICoreProbe {
public:
    /// Lets the concrete probe release its resources.
    virtual ~ICoreProbe() = default;

    /// The word read, only when the chip says that the core runs; else why
    /// it cannot be said.
    [[nodiscard]] virtual std::expected<CoreStatusWord, DspError>
    check() const = 0;
};

}  // namespace dsp
