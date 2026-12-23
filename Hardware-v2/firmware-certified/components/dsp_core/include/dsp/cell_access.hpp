// uses-cert: stamp-file GOLD 3376-36E6-964E-D865
/// @file
/// Diagnosis: carries out the accesses to single cells.
#pragma once

#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/audio_controls.hpp"
#include "dsp/cell_command.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// Runs in the DSP task, which checks before that the core runs.
// uses-cert: stamp GOLD D550-9F4F-1AC1-09FC
class CellAccess {
public:
    /// Uses the bus and delay of the ports, which must outlive this object.
    // uses-cert: stamp GOLD 7D2B-09EF-4BC4-8B8B
    explicit CellAccess(const AudioPorts& ports) noexcept
        : bus_(ports.bus), writer_(ports.bus, ports.delay) {}

    /// Safeloads the word, or reads the cell into the reading; a bus error
    /// is passed on.
    std::expected<void, DspError> run(const CellCommand& command);

private:
    IAdauBus& bus_;
    SafeloadWriter writer_;
};

}  // namespace dsp
