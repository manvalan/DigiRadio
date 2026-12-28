// uses-cert: stamp-file GOLD 4774-2383-6711-86D9
/// @file
/// The radio behind the port of the crystal job.
#pragma once

#include "api/crystal_job.hpp"
#include "core/monotonic_clock.hpp"
#include "radio/analog_state.hpp"
#include "radio/crystal_box.hpp"
#include "radio/crystal_settings.hpp"
#include "radio_api/radio_command_queue.hpp"
#include "radio_api/scan_call.hpp"

namespace radio_api {

/// What the crystal job port is built over. All must outlive it.
// uses-cert: stamp GOLD C6C8-FC0F-5754-CB66
struct CrystalJobPorts {
    /// The scans of the radio task and their data.
    ScanCall& scans;
    /// Whether the analog side is on.
    const radio::IAnalogState& analog;
    /// The values in use.
    const radio::CrystalSettings& settings;
    /// What the job found.
    const radio::CrystalBox& findings;
    /// The way to the radio task, for the factory.
    IRadioCommandQueue& queue;
    /// The clock the limit of the factory is told on.
    const core::IMonotonicClock& clock;
};

/// Implements the crystal job port over the scan slot of the radio task.
/// Reads come from the published data only. The factory goes through the
/// radio task, which refuses it while a job runs. It never powers the
/// analog side.
// uses-cert: stamp GOLD 8980-7F79-D865-DBDD
class CrystalJobAdapter final : public api::ICrystalJob {
public:
    /// Over the ports.
    // uses-cert: stamp GOLD E0A3-5D7A-9F32-E923
    explicit CrystalJobAdapter(const CrystalJobPorts& ports) noexcept
        : ports_(ports)
    {
    }

    /// See the interface.
    [[nodiscard]] std::expected<api::CrystalJobView, api::JobFailure>
    snapshot() const override;

    /// See the interface.
    [[nodiscard]] std::expected<void, api::JobFailure> start(
        const api::CrystalJobRequest& request) override;

    /// See the interface: only a crystal job that runs is cancelled.
    [[nodiscard]] std::expected<void, api::JobFailure> cancel() override;

    /// See the interface.
    [[nodiscard]] std::expected<api::CrystalInUseView, api::JobFailure>
    factory() override;

private:
    CrystalJobPorts ports_;
};

}  // namespace radio_api
