// uses-cert: stamp-file GOLD 13F3-142A-F692-D964
/// @file
/// Lending the chip without a pop.

#include "dsp/muted_maintenance.hpp"

namespace dsp {

// uses-cert: stamp GOLD 697D-294D-0DA0-F57E
std::expected<void, DspError> MutedMaintenance::beginMaintenance()
{
    if (service_.state() == DspState::Running) {
        // A core that cannot be silenced is not making sound worth keeping.
        static_cast<void>(controls_.silence());
    }
    return service_.beginMaintenance();
}

// uses-cert: stamp GOLD 8704-5386-21B1-9731
void MutedMaintenance::endMaintenance()
{
    service_.endMaintenance();
}

}  // namespace dsp
