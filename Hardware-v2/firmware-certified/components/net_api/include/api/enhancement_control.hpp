// uses-cert: stamp-file GOLD 0200-C884-DEB0-E20F
/// @file
/// Port to the sound enhancements, the test tone and the factory sound,
/// given by the owner of the DSP.
#pragma once

#include <cstdint>
#include <expected>

#include "api/port_failure.hpp"
#include "api/sound_constants.hpp"
#include "core/bounded.hpp"

namespace api {

/// The effect a level belongs to.
enum class EnhanceKind : std::uint8_t { Stereo, Bass };

/// Whether the test tone sounds.
enum class BeepState : std::uint8_t { On, Off };

/// Strength of an effect.
using EnhanceLevel = core::Bounded<std::uint8_t, EnhanceLevelRange>;

/// Changes the sound. Every call answers within kPortReplyTimeoutMs and
/// never powers the analog section: with it off the answer is AnalogOff. A
/// value the DSP refuses is Rejected.
// uses-cert: stamp GOLD EAA3-5813-F3BD-8399
class IEnhancementControl {
public:
    /// Lets the concrete port release its resources.
    virtual ~IEnhancementControl() = default;

    /// Applies and stores the level of one effect.
    [[nodiscard]] virtual std::expected<void, PortFailure> setLevel(
        EnhanceKind kind, EnhanceLevel level) = 0;

    /// Switches the test tone, live only: nothing is stored.
    [[nodiscard]] virtual std::expected<void, PortFailure> setBeep(
        BeepState state) = 0;

    /// Puts the factory profile back and stores it.
    [[nodiscard]] virtual std::expected<void, PortFailure> resetProfile()
        = 0;
};

}  // namespace api
