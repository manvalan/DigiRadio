// uses-cert: stamp-file GOLD 3659-F75A-5F43-2CFB
/// @file
/// Measure of one level meter of the running program.
#pragma once

#include <expected>

#include "core/quantity.hpp"
#include "dsp/adau_bus.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/meter_types.hpp"

namespace dsp {

/// Reads a meter cell. Only the task that owns the SPI bus may use it.
// uses-cert: stamp GOLD 3123-B3A9-0004-BFE3
class LevelMeter {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD 7C34-BE65-0D01-DE30
    LevelMeter(IAdauBus& bus, IDspDelay& delay) noexcept
        : bus_(bus), delay_(delay) {}

    /// The median of the levels of spread.reads reads, spread.step apart;
    /// of an even number, the mean of the two in the middle. A bus error
    /// ends the measure and is passed on.
    [[nodiscard]] std::expected<core::Level<core::ddBFS>, DspError> read(
        MeterId meter, PhaseSpread spread);

private:
    [[nodiscard]] std::expected<core::Level<core::ddBFS>, DspError> readOnce(
        MeterId meter) const;

    IAdauBus& bus_;
    IDspDelay& delay_;
};

}  // namespace dsp
