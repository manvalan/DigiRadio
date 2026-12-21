// uses-cert: stamp-file GOLD 448E-B15B-9D8B-1A29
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
// uses-cert: stamp GOLD A591-0DC6-A647-72FD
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
// uses-cert: stamp GOLD 3DDD-AFB0-748B-345B
class ProgramImage {
public:
    /// Checks magic, version, count, sizes and target zones of the whole
    /// image. Any defect gives DspError::BadImage and no image.
    [[nodiscard]] static std::expected<ProgramImage, DspError> parse(
        std::span<const std::uint8_t> bytes);

    /// The steps, in download order.
    // uses-cert: stamp GOLD E32B-AA5F-5A3C-5BDF
    [[nodiscard]] std::span<const ImageRecord> records() const
    {
        return records_;
    }

private:
    // uses-cert: stamp GOLD 1E96-650A-772D-DF2E
    explicit ProgramImage(std::vector<ImageRecord> records)
        : records_(std::move(records))
    {
    }

    std::vector<ImageRecord> records_;
};

}  // namespace dsp
