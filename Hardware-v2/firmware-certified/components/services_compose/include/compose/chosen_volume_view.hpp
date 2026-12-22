// uses-cert: stamp-file GOLD 7B32-5329-9198-9458
/// @file
/// The chosen volume, read from what is remembered.
#pragma once

#include "svc/playback_view.hpp"
#include "svc/volume_port.hpp"

namespace compose {

/// The one place of the listener's volume is the playback memory.
// uses-cert: stamp GOLD 0DD4-B4FE-8094-E685
class ChosenVolumeView final : public svc::IChosenVolume {
public:
    /// The view must outlive this.
    explicit ChosenVolumeView(const svc::IPlaybackView& view) noexcept;

    /// The remembered volume, in dB.
    [[nodiscard]] int volumeDb() const override;

private:
    const svc::IPlaybackView& view_;
};

}  // namespace compose
