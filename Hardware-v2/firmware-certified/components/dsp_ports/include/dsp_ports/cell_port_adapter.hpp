// uses-cert: stamp-file GOLD D433-28EF-BBE5-FA3B
/// @file
/// Diagnosis: the cell port over the mailbox of the DSP task.
#pragma once

#include <expected>

#include "api/cell_port.hpp"
#include "dsp/audio_mailbox.hpp"
#include "dsp/cell_command.hpp"

namespace dsp_ports {

/// For one asking task at a time, as the HTTP server is: there is one
/// reading. It blocks, so it must not be called from the DSP task.
// uses-cert: stamp GOLD 68B7-44F6-8CA1-F0ED
class CellPortAdapter final : public api::ICellPort {
public:
    /// Uses the mailbox, which must outlive this object.
    // uses-cert: stamp GOLD 480B-9FFE-E8FD-61E5
    explicit CellPortAdapter(dsp::AudioMailbox& mailbox) noexcept
        : mailbox_(mailbox) {}

    [[nodiscard]] std::expected<void, api::PortFailure> write(
        dsp::CellAddress cell, dsp::ParamWord word) override;

    [[nodiscard]] std::expected<dsp::ParamWord, api::PortFailure> read(
        dsp::CellAddress cell) override;

private:
    [[nodiscard]] std::expected<void, api::PortFailure> send(
        const dsp::CellCommand& command);

    dsp::AudioMailbox& mailbox_;
    dsp::CellReading reading_;
};

}  // namespace dsp_ports
