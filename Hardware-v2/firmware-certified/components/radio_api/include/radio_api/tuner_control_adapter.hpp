// uses-cert: stamp-file GOLD C911-31C6-D703-3754
/// @file
/// The radio behind the tuner port of the HTTP layer.
#pragma once

#include <optional>

#include "api/tuner_control.hpp"
#include "radio/programme_metadata.hpp"
#include "radio/radio_health_source.hpp"
#include "radio/rds_source.hpp"
#include "radio/service_list_box.hpp"
#include "core/monotonic_clock.hpp"
#include "radio_api/radio_command_queue.hpp"

namespace radio_api {

/// What the adapter is given. All must outlive it.
// uses-cert: stamp GOLD 3D6D-4A2C-C2A7-5954
struct TunerAdapterPorts {
    /// The way to the radio task.
    IRadioCommandQueue& queue;
    /// The published health.
    const radio::IRadioHealthSource& health;
    /// The published DAB services.
    const radio::IServiceListSource& services;
    /// The clock the deadlines are told on.
    const core::IMonotonicClock& clock;
    /// The published programme on air.
    const radio::IProgrammeMetadataSource& programme;
    /// The published RDS.
    const radio::IRdsSource& rds;
};

/// Implements api::ITunerControl over the radio task. status() and
/// services() read what is published and ask nothing of the radio. tune()
/// and play() answer synchronously, each within one budget
/// (reply_budget_constants.hpp). It never powers the analog side.
// uses-cert: stamp GOLD F85A-6B01-02B7-A6BC
class TunerControlAdapter final : public api::ITunerControl {
public:
    /// The collaborators must outlive the adapter.
    explicit TunerControlAdapter(const TunerAdapterPorts& ports) noexcept;

    /// The state of the tuner as last published; it never fails.
    [[nodiscard]] std::expected<api::TunerStatusView, api::PortFailure>
    status() const override;

    /// Tunes, booting the band when needed. Rejected, with nothing asked of
    /// the radio, for a frequency or index outside the plan. The antenna
    /// capacitor override is not supported and is ignored.
    [[nodiscard]] std::expected<api::TunerStatusView, api::PortFailure> tune(
        const api::TuneRequest& request) override;

    /// Plays a service, loading the list first when none is published.
    [[nodiscard]] std::expected<void, api::PortFailure> play(
        const api::PlayRequest& request) override;

    /// Not supported: always Unavailable.
    [[nodiscard]] std::expected<std::uint32_t, api::PortFailure> seek(
        api::SeekDirection direction) override;

    /// The programmes of the list last published; none when there is no
    /// list.
    [[nodiscard]] std::expected<std::vector<api::DabServiceView>,
                                api::PortFailure>
    services() const override;

private:
    /// The status of a health, with the published DAB programme or RDS.
    [[nodiscard]] api::TunerStatusView viewOf(
        const radio::RadioHealth& health) const;

    /// The instant the budget ends.
    [[nodiscard]] core::Instant<core::ms> deadlineAfter(
        core::Delay<core::ms> budget) const;

    /// Submits a command; the health after it when it worked.
    [[nodiscard]] std::expected<radio::RadioHealth, api::PortFailure> run(
        const radio::RadioCommand& command, core::Instant<core::ms> deadline);

    /// Loads the list when none, or an empty one, is published.
    [[nodiscard]] std::expected<void, api::PortFailure> ensureList(
        core::Instant<core::ms> deadline);

    TunerAdapterPorts ports_;
};

}  // namespace radio_api
