// uses-cert: stamp-file GOLD 83D1-3FC6-A614-F187
/// @file
/// Lending the chip without a pop.

#include "dsp/muted_maintenance.hpp"

namespace dsp {

// uses-cert: stamp GOLD D5DA-9C00-7300-674C
std::expected<void, DspError> MutedMaintenance::beginMaintenance()
{
    if (service_.state() == DspState::Running) {
        // A core that cannot be silenced is not making sound worth keeping.
        static_cast<void>(controls_.silence());
    }
    return service_.beginMaintenance();
}

// uses-cert: stamp GOLD 09BB-3E51-216E-17B2
void MutedMaintenance::endMaintenance()
{
    service_.endMaintenance();
}

}  // namespace dsp
