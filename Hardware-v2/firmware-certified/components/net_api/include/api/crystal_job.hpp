// uses-cert: stamp-file GOLD BE1C-3A03-43C0-72A9
/// @file
/// Port to the crystal job, given by the owner of the radio.
#pragma once

#include <expected>

#include "api/crystal_job_views.hpp"
#include "api/job_failure.hpp"

namespace api {

/// Starts, reads and ends the crystal job. The job goes on by itself after
/// start: no method waits for it. Its proposal is applied by the route of
/// the crystal calibration. Only the NVS namespace dr_radio is written; the
/// EEPROM record is never written.
// uses-cert: stamp GOLD 5F66-860E-714D-238C
class ICrystalJob {
public:
    /// Lets the concrete port release its resources.
    virtual ~ICrystalJob() = default;

    /// The last job of this boot and the values in use, from memory: no
    /// command reaches the tuner.
    [[nodiscard]] virtual std::expected<CrystalJobView, JobFailure>
    snapshot() const = 0;

    /// Queues a job. AnalogOff, Busy while another job runs, InvalidValue
    /// for a station outside the FM band. It never powers the analog side.
    [[nodiscard]] virtual std::expected<void, JobFailure> start(
        const CrystalJobRequest& request) = 0;

    /// Stops a job that runs; the radio goes back to what played. Nothing
    /// to do is not a failure.
    [[nodiscard]] virtual std::expected<void, JobFailure> cancel() = 0;

    /// Erases the NVS record: the EEPROM record, when there is one, or the
    /// factory values are in use from the next start of the chip. Busy
    /// while a job runs, AnalogOff with the audio off (it goes through the
    /// radio task).
    [[nodiscard]] virtual std::expected<CrystalInUseView, JobFailure>
    factory() = 0;
};

}  // namespace api
