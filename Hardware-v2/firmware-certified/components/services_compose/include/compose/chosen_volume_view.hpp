// uses-cert: stamp-file GOLD 405E-251B-A4CB-0241
/// @file
/// The chosen volume, read from what is remembered.
#pragma once

#include "svc/playback_view.hpp"
#include "svc/volume_port.hpp"

namespace compose {

/// The one place of the listener's volume is the playback memory.
// uses-cert: stamp GOLD 86CA-0B58-1510-913B
class ChosenVolumeView final : public svc::IChosenVolume {
public:
    /// The view must outlive this.
    explicit ChosenVolumeView(const svc::IPlaybackView& view) noexcept;

    /// The remembered volume.
    [[nodiscard]] core::VolumeLevel volume() const override;

private:
    const svc::IPlaybackView& view_;
};

}  // namespace compose
