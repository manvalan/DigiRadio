// uses-cert: stamp-file GOLD 65AA-30E0-9B42-7EB8
/// @file
/// Commands on the parametric EQ of the running program.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/eq_settings.hpp"
#include "dsp/verified_stage_writer.hpp"

namespace dsp {

/// Writes one EQ stage at a time. With the core stopped a command gives
/// CoreNotRunning and writes nothing.
// uses-cert: stamp GOLD E6BC-57E5-4A76-AF13
class EqWriter {
public:
    /// Uses the stage writer, which must outlive this object.
    // uses-cert: stamp GOLD 94E0-A0F2-8D66-AD8D
    explicit EqWriter(VerifiedStageWriter& stages) noexcept
        : stages_(stages) {}

    /// Makes the stage a peaking filter; at 0 dB it puts back the shipped
    /// filter instead. The locked stage, or coefficients that do not fit in
    /// 8.24, are DspError::BadArgument; an unstable filter is
    /// DspError::Unstable.
    std::expected<void, DspError> setBand(
        EqStage stage, const EqBandSetting& setting);

    /// Puts back the filter the program ships with, in any stage.
    std::expected<void, DspError> restoreBand(EqStage stage);

private:
    VerifiedStageWriter& stages_;
};

}  // namespace dsp
