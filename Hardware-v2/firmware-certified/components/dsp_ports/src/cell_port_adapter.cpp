// uses-cert: stamp-file GOLD F743-5666-0952-1398
/// @file
/// The cell port over the mailbox of the DSP task.

#include "dsp_ports/cell_port_adapter.hpp"

#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"
#include "dsp_ports/profile_mapping.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD 6507-5D80-4C80-1187
std::expected<void, api::PortFailure> CellPortAdapter::write(
    dsp::CellAddress cell, dsp::ParamWord word)
{
    return send(dsp::WriteCell{cell, word});
}

// uses-cert: stamp GOLD 5AAE-E11C-6131-3BA5
std::expected<dsp::ParamWord, api::PortFailure> CellPortAdapter::read(
    dsp::CellAddress cell)
{
    return send(dsp::ReadCell{cell, &reading_}).transform([this] {
        return reading_.last();
    });
}

// uses-cert: stamp GOLD 7BA5-11E5-ABEB-5F1D
std::expected<void, api::PortFailure> CellPortAdapter::send(
    const dsp::CellCommand& command)
{
    return carryOut(mailbox_, command, kCommandTimeout)
        .transform_error(portFailureOf);
}

}  // namespace dsp_ports
