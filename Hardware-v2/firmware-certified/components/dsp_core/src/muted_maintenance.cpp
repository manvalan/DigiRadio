// uses-cert: stamp-file GOLD A6BF-BA62-1C7C-FB07
/// @file
/// Lending the chip without a pop.

#include "dsp/muted_maintenance.hpp"

namespace dsp {

// uses-cert: stamp GOLD 904B-C719-1B36-4026
std::expected<void, DspError> MutedMaintenance::beginMaintenance()
{
    if (service_.state() == DspState::Running) {
        // A core that cannot be muted is not making sound worth keeping.
        static_cast<void>(controls_.mute());
    }
    return service_.beginMaintenance();
}

// uses-cert: stamp GOLD 8212-7DF1-A3C4-4F97
void MutedMaintenance::endMaintenance()
{
    service_.endMaintenance();
}

}  // namespace dsp
