// uses-cert: stamp-file GOLD F786-7A29-1A57-EF97
/// @file
/// The bytes of one place that holds the program.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "dsp/program_source.hpp"

namespace dsp {

/// One place that holds the program: the file of U3 with its header, or
/// the bare image inside the firmware.
// uses-cert: stamp GOLD 60F7-DBAD-9534-EEFC
class IProgramBytes {
public:
    /// Lets the concrete place release its resources.
    virtual ~IProgramBytes() = default;

    /// The raw bytes of the place. They must outlive every image made of
    /// them.
    [[nodiscard]] virtual std::expected<std::span<const std::uint8_t>,
                                        ProgramFileDefect>
    bytes() const = 0;
};

}  // namespace dsp
