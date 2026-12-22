// uses-cert: stamp-file GOLD 7307-6A61-CB29-EC79
/// @file
/// Stereo spread of the program.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/enhance_level.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// Writes the parameters of the stereo image, each group in one safeload.
// uses-cert: stamp GOLD B3E9-C01F-C29A-4A53
class StereoImage {
public:
    /// Uses the writer, which must outlive this object.
    // uses-cert: stamp GOLD 8978-DBDA-5DAB-3B49
    explicit StereoImage(SafeloadWriter& writer) noexcept : writer_(writer) {}

    /// Makes the spread this deep: 0 is none, 100 as compiled.
    std::expected<void, DspError> setSpread(EnhanceLevel level);

private:
    SafeloadWriter& writer_;
};

}  // namespace dsp
