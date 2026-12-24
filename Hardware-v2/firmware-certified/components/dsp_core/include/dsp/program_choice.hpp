// uses-cert: stamp-file GOLD 40C5-AC96-1A28-6F12
/// @file
/// Which program the DSP gets: the file of U3, or the internal copy.
#pragma once

#include <optional>

#include "dsp/program_bytes.hpp"
#include "dsp/program_identity.hpp"
#include "dsp/program_image.hpp"
#include "dsp/program_source.hpp"

namespace dsp {

/// Takes the program of U3 when its file is good, else the internal copy,
/// and remembers why.
// uses-cert: stamp GOLD B623-6E88-243F-52F7
class ProgramChoice {
public:
    /// Chooses between these places; both must outlive this object.
    // uses-cert: stamp GOLD 6AD2-8578-6FFA-2618
    ProgramChoice(const IProgramBytes& u3, const IProgramBytes& internal,
                  const ProgramIdentity& expected)
        : u3_(u3), internal_(internal), expected_(expected)
    {
    }

    /// Reads the places and chooses.
    void choose();

    /// The chosen image; none before choose() and when both are bad.
    // uses-cert: stamp GOLD A236-B61F-7979-7C94
    [[nodiscard]] const std::optional<ProgramImage>& image() const
    {
        return image_;
    }

    /// Where the choice fell; none before choose().
    // uses-cert: stamp GOLD E17C-F38F-B3E4-4411
    [[nodiscard]] const std::optional<ProgramProvenance>& provenance() const
    {
        return provenance_;
    }

private:
    /// The image of the file of U3, or why it is not used.
    [[nodiscard]] std::expected<ProgramImage, ProgramFileDefect>
    imageOfU3() const;

    /// The image of the internal copy, when it is good.
    [[nodiscard]] std::optional<ProgramImage> internalImage() const;

    const IProgramBytes& u3_;
    const IProgramBytes& internal_;
    ProgramIdentity expected_;
    std::optional<ProgramImage> image_;
    std::optional<ProgramProvenance> provenance_;
};

}  // namespace dsp
