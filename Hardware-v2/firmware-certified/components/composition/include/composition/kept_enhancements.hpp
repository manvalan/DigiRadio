// uses-cert: stamp-file GOLD 715B-34D1-C63C-0192
/// @file
/// The enhancement levels of an image that cannot change them yet.
#pragma once

#include <expected>

#include "api/enhancement_control.hpp"

namespace composition {

/// Accepts a level and leaves the sound as the program plays it: igiRadio
/// posts both levels after every change of the volume and shows an error if
/// either is refused. Nothing is stored; GET /api/audio/profile still shows
/// the levels of the chip. To be replaced by the port of the DSP.
// uses-cert: stamp GOLD 57F3-D5F1-4A4A-FF78
class KeptEnhancements final : public api::IEnhancementControl {
public:
    /// Succeeds without writing anything.
    [[nodiscard]] std::expected<void, api::PortFailure> setLevel(
        api::EnhanceKind kind, api::EnhanceLevel level) override;

    /// Unavailable: there is no test tone.
    [[nodiscard]] std::expected<void, api::PortFailure> setBeep(
        api::BeepState state) override;

    /// Unavailable: there is nothing stored to reset.
    [[nodiscard]] std::expected<void, api::PortFailure> resetProfile()
        override;
};

}  // namespace composition
