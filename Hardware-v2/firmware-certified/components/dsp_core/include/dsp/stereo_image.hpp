// uses-cert: stamp-file GOLD B0B8-9CA7-24EF-4F54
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
// uses-cert: stamp GOLD 8870-34AD-F23D-9E51
class StereoImage {
public:
    /// Uses the writer, which must outlive this object.
    // uses-cert: stamp GOLD 8305-7834-454C-A12E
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
