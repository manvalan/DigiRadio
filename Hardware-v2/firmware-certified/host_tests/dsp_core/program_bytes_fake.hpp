// uses-cert: stamp-file GOLD 081C-8C95-2E22-04E2
/// @file
/// A place of program bytes in memory, for the tests.
#pragma once

#include <optional>

#include "dsp/program_bytes.hpp"
#include "dsp/program_file.hpp"
#include "program_file_test_constants.hpp"
#include "service_bench.hpp"

namespace dsp::test {

/// The file of the image, made for this firmware.
// uses-cert: stamp GOLD 46B4-2676-29CE-9F9D
inline Buffer fileOf(const Buffer& image)
{
    Buffer out(kFileHeaderSize + image.size());
    if (!dsp::makeProgramFile(image, dsp::kFirmwareProgramIdentity, out)) {
        return {};
    }
    return out;
}

/// The file of the committed image.
// uses-cert: stamp GOLD CFEE-A6C1-98BD-EBA4
inline Buffer committedFile()
{
    return fileOf(committedImage());
}

/// Gives the bytes it holds, or the defect set on it.
// uses-cert: stamp GOLD 1F6F-AF5A-E519-9E39
class FakeProgramBytes final : public dsp::IProgramBytes {
public:
    /// Holds these bytes.
    // uses-cert: stamp GOLD 9288-F42C-9179-3142
    explicit FakeProgramBytes(Buffer bytes) : held(std::move(bytes)) {}

    /// The bytes held, or the defect.
    [[nodiscard]] std::expected<std::span<const std::uint8_t>,
                                dsp::ProgramFileDefect>
    // uses-cert: stamp GOLD 5E81-68D2-EF15-8FE4
    bytes() const override
    {
        if (defect) {
            return std::unexpected(*defect);
        }
        return std::span<const std::uint8_t>{held};
    }

    /// The bytes of the place.
    Buffer held;
    /// Set to make the read fail.
    std::optional<dsp::ProgramFileDefect> defect;
};

}  // namespace dsp::test
