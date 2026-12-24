// uses-cert: stamp-file GOLD 37F1-EED9-5D4E-75D5
/// @file
/// Reading of the remembered volume.

#include "compose/chosen_volume_view.hpp"

namespace compose {

// uses-cert: stamp GOLD C050-01F3-A159-7022
ChosenVolumeView::ChosenVolumeView(const svc::IPlaybackView& view) noexcept
    : view_(view)
{
}

// uses-cert: stamp GOLD 2298-0830-8F43-6201
core::VolumeLevel ChosenVolumeView::volume() const
{
    return view_.current().volume();
}

}  // namespace compose
