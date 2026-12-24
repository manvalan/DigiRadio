// uses-cert: stamp-file GOLD 2301-B370-23F6-EFB7
/// @file
/// Carries out safeload plans on the ADAU1452.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/safeload.hpp"

namespace dsp {

/// The two cells of a stereo parameter.
// uses-cert: stamp GOLD 0D06-EE5D-B654-8449
struct StereoCells {
    /// Left channel cell.
    std::uint16_t left;
    /// Right channel cell.
    std::uint16_t right;
};

/// Writes parameter cells through the safeload registers, so that the core
/// never sees a half-written value.
// uses-cert: stamp GOLD A30C-4D12-5BC2-210F
class SafeloadWriter {
public:
    /// Uses the bus and delay, which must outlive this object.
    // uses-cert: stamp GOLD 539D-A561-D262-4BDC
    SafeloadWriter(IAdauBus& bus, IDspDelay& delay) noexcept
        : bus_(bus), delay_(delay) {}

    /// Writes the plan in order, then waits one frame for the transfer. The
    /// first bus error ends it, so a failed plan is never triggered.
    std::expected<void, DspError> apply(const SafeloadPlan& plan);

    /// Safeloads one cell.
    std::expected<void, DspError> writeWord(
        std::uint16_t cell, std::int32_t value);

    /// Safeloads the same value into the left cell, then the right one.
    std::expected<void, DspError> writeStereo(
        const StereoCells& cells, std::int32_t value);

private:
    IAdauBus& bus_;
    IDspDelay& delay_;
};

}  // namespace dsp
