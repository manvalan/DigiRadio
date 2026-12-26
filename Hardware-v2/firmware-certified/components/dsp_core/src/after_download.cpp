// uses-cert: stamp-file GOLD 82A4-53C0-7450-47AF
/// @file
/// What the strips of program v6 need after a download.

#include "dsp/after_download.hpp"

#include "dsp/cell_map_v6_inputs_constants.hpp"
#include "dsp/cell_map_v6_strips_constants.hpp"
#include "dsp/shipped_strip_constants.hpp"

namespace dsp::mixer {

// The defaults the firmware relies on and therefore does not write. A new
// export that changes one stops the build here.
static_assert(v6::kShippedInVolRadioLeft.value() == kShippedUnityWord);
static_assert(v6::kShippedInVolRadioRight.value() == kShippedUnityWord);
static_assert(v6::kShippedInVolBluetoothLeft.value() == kShippedClosedWord);
static_assert(v6::kShippedInVolBluetoothRight.value() == kShippedClosedWord);
static_assert(v6::kShippedInVolEsp32Left.value() == kShippedClosedWord);
static_assert(v6::kShippedInVolEsp32Right.value() == kShippedClosedWord);
static_assert(v6::kShippedInMuteRadioLeft.value() == kShippedUnityWord);
static_assert(v6::kShippedInMuteRadioRight.value() == kShippedUnityWord);
static_assert(v6::kShippedInMuteBluetoothLeft.value() == kShippedUnityWord);
static_assert(v6::kShippedInMuteBluetoothRight.value() == kShippedUnityWord);
static_assert(v6::kShippedInMuteEsp32Left.value() == kShippedUnityWord);
static_assert(v6::kShippedInMuteEsp32Right.value() == kShippedUnityWord);
static_assert(v6::kShippedMixHeadroomLeft.value() == kShippedUnityWord);
static_assert(v6::kShippedMixHeadroomRight.value() == kShippedUnityWord);
static_assert(v6::kShippedOutVolEsp32Left.value() == kShippedUnityWord);
static_assert(v6::kShippedOutVolEsp32Right.value() == kShippedUnityWord);
static_assert(v6::kShippedOutVolToslinkLeft.value() == kShippedUnityWord);
static_assert(v6::kShippedOutVolToslinkRight.value() == kShippedUnityWord);
static_assert(v6::kShippedOutMuteEsp32Left.value() == kShippedUnityWord);
static_assert(v6::kShippedOutMuteEsp32Right.value() == kShippedUnityWord);

// uses-cert: stamp GOLD 058D-74AA-AF25-EF3F
std::expected<void, DspError> applyStripDefaults(OutputStripWriter& outputs)
{
    return outputs.mute(MixerOutput::Toslink, MuteState::Muted);
}

}  // namespace dsp::mixer
