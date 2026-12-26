// uses-cert: stamp-file GOLD CF0A-659B-2419-2798
/// @file
/// The beep of program v6 over the programme.

#include "dsp/beep_route.hpp"

#include "dsp/audio_constants.hpp"
#include "dsp/ducking.hpp"
#include "dsp/path_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 72FD-51FE-95DE-DF5E
std::expected<void, DspError> BeepRoute::start()
{
    // Noted before the write: a duck half written is still to be undone.
    ducked_ = true;
    return duck(DuckState::On).and_then([this] {
        return writer_.writeWord(v6::kCellBeepPressed, kBeepOn);
    });
}

// uses-cert: stamp GOLD 72A3-7A10-99D2-4A39
std::expected<void, DspError> BeepRoute::stop()
{
    return writer_.writeWord(v6::kCellBeepPressed, kBeepOff);
}

// uses-cert: stamp GOLD C22F-E9A5-738F-3374
std::expected<void, DspError> BeepRoute::release()
{
    if (!ducked_) {
        return {};
    }
    return duck(DuckState::Off).transform([this] { ducked_ = false; });
}

/// The depth is inside the range of a duck by its definition.
// uses-cert: stamp GOLD 99F3-B02D-FCDA-4962
std::expected<void, DspError> BeepRoute::duck(DuckState state)
{
    return DuckDepth::make(kBeepDuckDb)
        .and_then([this, state](DuckDepth depth) {
            return Ducking{writer_}.set({state, depth});
        });
}

}  // namespace dsp
