// uses-cert: stamp-file GOLD AD89-8158-5DEE-E969
/// @file
/// The chosen volume, read from what is remembered.
#pragma once

#include "svc/playback_view.hpp"
#include "svc/volume_port.hpp"

namespace compose {

/// The one place of the listener's volume is the playback memory.
// uses-cert: stamp GOLD 9D12-AAC4-1563-2314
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
