// uses-cert: stamp-file GOLD E0D8-AAEF-8E98-6E69
/// @file
/// Stereo spread and output matrix of the program.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/enhance_level.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/sound_command.hpp"

namespace dsp {

/// Writes the parameters of the stereo image, each group in one safeload.
// uses-cert: stamp GOLD 0673-CDA0-117D-659E
class StereoImage {
public:
    /// Uses the writer, which must outlive this object.
    // uses-cert: stamp GOLD 8978-DBDA-5DAB-3B49
    explicit StereoImage(SafeloadWriter& writer) noexcept : writer_(writer) {}

    /// Makes the spread this deep: 0 is none, 100 as compiled.
    std::expected<void, DspError> setSpread(EnhanceLevel level);

    /// Writes the four matrix gains in one safeload: balance turns down the
    /// output of the other side, width moves between mono and wider than
    /// recorded.
    std::expected<void, DspError> setMatrix(const MatrixSetting& setting);

private:
    SafeloadWriter& writer_;
};

}  // namespace dsp
