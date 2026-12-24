// uses-cert: stamp-file GOLD AC5B-4272-EF5B-3102
/// @file
/// The first fill of U3.

#include "dsp/program_seeder.hpp"

#include "dsp/program_file.hpp"
#include "dsp/program_image.hpp"

namespace dsp {

// uses-cert: stamp GOLD 1B53-C3DA-7364-6590
SeedDecision ProgramSeeder::decide(const ProgramProvenance& provenance)
{
    if (!provenance.reason
        || provenance.reason == ProgramFileDefect::VolumeNotReady
        || provenance.reason == ProgramFileDefect::ReadError) {
        return SeedDecision::Keep;
    }
    return SeedDecision::Write;
}

std::expected<std::span<const std::uint8_t>, ProgramFileDefect>
// uses-cert: stamp GOLD BBEB-070F-DAF6-05F0
ProgramSeeder::prepare(std::span<std::uint8_t> buffer) const
{
    const auto image = internal_.bytes();
    if (!image) {
        return std::unexpected(image.error());
    }
    if (!ProgramImage::parse(*image)) {
        return std::unexpected(ProgramFileDefect::BadImage);
    }
    return makeProgramFile(*image, identity_, buffer);
}

}  // namespace dsp
