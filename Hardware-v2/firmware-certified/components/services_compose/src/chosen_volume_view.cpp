// uses-cert: stamp-file GOLD 1148-E71F-781E-4365
/// @file
/// Reading of the remembered volume.

#include "compose/chosen_volume_view.hpp"

namespace compose {

// uses-cert: stamp GOLD 58BC-A9BE-8A09-9381
ChosenVolumeView::ChosenVolumeView(const svc::IPlaybackView& view) noexcept
    : view_(view)
{
}

// uses-cert: stamp GOLD AC1E-B35B-1233-1DAE
int ChosenVolumeView::volumeDb() const { return view_.current().volumeDb(); }

}  // namespace compose
