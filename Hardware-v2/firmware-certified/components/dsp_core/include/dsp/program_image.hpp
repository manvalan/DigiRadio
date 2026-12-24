// uses-cert: stamp-file GOLD 58CF-9C9F-BFBA-AA44
/// @file
/// The DSP program image, checked as a whole before any step is used.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <utility>
#include <vector>

#include "dsp/dsp_error.hpp"
#include "dsp/dsp_image_constants.hpp"

namespace dsp {

/// What a record asks the loader to do.
enum class RecordKind : std::uint8_t {
    Write = kImageKindWrite,
    Delay = kImageKindDelay,
};

/// One step of the download. The data lives in the parsed bytes.
// uses-cert: stamp GOLD 7F55-B056-54BC-EC0E
struct ImageRecord {
    /// Write or delay.
    RecordKind kind;
    /// First register or memory address written; 0 for a delay.
    std::uint16_t address;
    /// Bytes to write, or the delay count.
    std::span<const std::uint8_t> data;
};

/// A valid image (format in dsp_image_constants.hpp). It only exists when
/// every record passed the checks; it refers to the parsed bytes, which
/// must outlive it.
// uses-cert: stamp GOLD 17D0-9BFF-98A3-475B
class ProgramImage {
public:
    /// Checks magic, version, count, sizes and target zones of the whole
    /// image. Any defect gives DspError::BadImage and no image.
    [[nodiscard]] static std::expected<ProgramImage, DspError> parse(
        std::span<const std::uint8_t> bytes);

    /// The steps, in download order.
    // uses-cert: stamp GOLD 2AA9-7504-90DC-5601
    [[nodiscard]] std::span<const ImageRecord> records() const
    {
        return records_;
    }

private:
    // uses-cert: stamp GOLD 2A3A-306D-8009-CEEF
    explicit ProgramImage(std::vector<ImageRecord> records)
        : records_(std::move(records))
    {
    }

    std::vector<ImageRecord> records_;
};

}  // namespace dsp
