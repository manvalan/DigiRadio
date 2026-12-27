// uses-cert: stamp-file GOLD 3386-1F7F-E688-294F
/// @file
/// Which inputs of the v6 mixer a scene may open.
#pragma once

#include <cstdint>

#include "dsp/mixer_types.hpp"

namespace dsp::mixer {

/// Whether an input may be opened.
enum class InputAvailability : std::uint8_t { Available, Unavailable };

/// Tells which inputs may be opened. Any task may ask: it never waits.
// uses-cert: stamp GOLD 3223-4191-479A-C9C6
class IInputAvailability {
public:
    /// Lets the concrete answer release its resources.
    virtual ~IInputAvailability() = default;

    /// The input as it may be used.
    [[nodiscard]] virtual InputAvailability of(
        MixerInput input) const noexcept = 0;
};

}  // namespace dsp::mixer
