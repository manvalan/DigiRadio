// uses-cert: stamp-file GOLD 2137-E00D-BA3C-9EA0
/// @file
/// The first fill of U3: whether to write the program file, and its bytes.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "dsp/program_bytes.hpp"
#include "dsp/program_identity.hpp"
#include "dsp/program_source.hpp"

namespace dsp {

/// What to do with the program file of U3.
enum class SeedDecision : std::uint8_t { Keep, Write };

/// Decides the first fill and prepares it from the internal copy. The
/// writing belongs to the filesystem task, the only writer of U3.
// uses-cert: stamp GOLD 843F-E610-FE2A-87A9
class ProgramSeeder {
public:
    /// Fills from this internal copy, which must outlive this object.
    // uses-cert: stamp GOLD 15FC-6408-83A4-0C72
    ProgramSeeder(const IProgramBytes& internal,
                  const ProgramIdentity& identity)
        : internal_(internal), identity_(identity)
    {
    }

    /// Write when the file is missing or bad; keep a good file, and keep
    /// whatever is there when U3 could not be read.
    [[nodiscard]] static SeedDecision decide(
        const ProgramProvenance& provenance);

    /// Puts the file of the internal image at the start of the buffer and
    /// gives the bytes to write. Nothing is made of an image that does not
    /// parse.
    [[nodiscard]] std::expected<std::span<const std::uint8_t>,
                                ProgramFileDefect>
    prepare(std::span<std::uint8_t> buffer) const;

private:
    const IProgramBytes& internal_;
    ProgramIdentity identity_;
};

}  // namespace dsp
