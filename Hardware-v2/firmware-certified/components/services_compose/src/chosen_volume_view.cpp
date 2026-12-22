// uses-cert: stamp-file GOLD 5030-F126-7FFD-82C3
/// @file
/// Reading of the remembered volume.

#include "compose/chosen_volume_view.hpp"

namespace compose {

// uses-cert: stamp GOLD 0147-0854-3301-4D5D
ChosenVolumeView::ChosenVolumeView(const svc::IPlaybackView& view) noexcept
    : view_(view)
{
}

// uses-cert: stamp GOLD 492E-5A40-35E5-E19E
core::VolumeLevel ChosenVolumeView::volume() const
{
    return view_.current().volume();
}

}  // namespace compose
