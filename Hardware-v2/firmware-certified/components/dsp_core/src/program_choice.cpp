// uses-cert: stamp-file GOLD 442E-B270-8CB8-9390
/// @file
/// The choice of the program of the DSP.

#include "dsp/program_choice.hpp"

#include <utility>

#include "dsp/program_file.hpp"

namespace dsp {

// uses-cert: stamp GOLD FB10-4E11-8846-819B
void ProgramChoice::choose()
{
    auto fromU3 = imageOfU3();
    if (fromU3) {
        image_ = std::move(*fromU3);
        provenance_ = ProgramProvenance{ProgramSource::U3, std::nullopt};
        return;
    }
    image_ = internalImage();
    provenance_ = ProgramProvenance{ProgramSource::Internal, fromU3.error()};
}

// uses-cert: stamp GOLD B4D7-881D-3FE2-F17B
std::expected<ProgramImage, ProgramFileDefect> ProgramChoice::imageOfU3()
    const
{
    const auto file = u3_.bytes();
    if (!file) {
        return std::unexpected(file.error());
    }
    const auto held = parseProgramFile(*file, expected_);
    if (!held) {
        return std::unexpected(held.error());
    }
    auto image = ProgramImage::parse(*held);
    if (!image) {
        return std::unexpected(ProgramFileDefect::BadImage);
    }
    return std::move(*image);
}

// uses-cert: stamp GOLD BC0A-2FA0-86E8-0653
std::optional<ProgramImage> ProgramChoice::internalImage() const
{
    const auto bytes = internal_.bytes();
    if (!bytes) {
        return std::nullopt;
    }
    auto image = ProgramImage::parse(*bytes);
    if (!image) {
        return std::nullopt;
    }
    return std::move(*image);
}

}  // namespace dsp
