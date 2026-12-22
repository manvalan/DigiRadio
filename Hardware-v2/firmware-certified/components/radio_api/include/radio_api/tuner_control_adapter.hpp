// uses-cert: stamp-file GOLD 8261-8D2C-118B-DC67
/// @file
/// The radio behind the tuner port of the HTTP layer.
#pragma once

#include <optional>

#include "api/tuner_control.hpp"
#include "radio/radio_health_source.hpp"
#include "radio_api/radio_command_queue.hpp"

namespace radio_api {

/// Implements api::ITunerControl over the radio task. status() reads the
/// published health; every other call but seek() goes through the queue,
/// waiting at most api::kPortReplyTimeoutMs for each request. play() and
/// services() may make up to three requests, and move service lists of
/// about 2 KB over the stack of the caller. It never powers the analog side.
// uses-cert: stamp GOLD 973E-BD6E-1BF4-8998
class TunerControlAdapter final : public api::ITunerControl {
public:
    /// The queue and the source must outlive the adapter.
    TunerControlAdapter(IRadioCommandQueue& queue,
                        const radio::IRadioHealthSource& health) noexcept;

    /// The state of the tuner as last published; it never fails.
    [[nodiscard]] std::expected<api::TunerStatusView, api::PortFailure>
    status() const override;

    /// Tunes, booting the band when needed. Rejected, with nothing asked of
    /// the radio, for a frequency or index outside the plan. The antenna
    /// capacitor override is not supported and is ignored.
    [[nodiscard]] std::expected<api::TunerStatusView, api::PortFailure> tune(
        const api::TuneRequest& request) override;

    /// Plays a service, reading the list first when there is none.
    [[nodiscard]] std::expected<void, api::PortFailure> play(
        const api::PlayRequest& request) override;

    /// Not supported: always Unavailable.
    [[nodiscard]] std::expected<std::uint32_t, api::PortFailure> seek(
        api::SeekDirection direction) override;

    /// The programmes of the ensemble. It asks the radio to read the list
    /// when there is none or it is empty: const for the port, which sees no
    /// change of the tuner.
    [[nodiscard]] std::expected<std::vector<api::DabServiceView>,
                                api::PortFailure>
    services() const override;

private:
    /// Submits a command; the health after it when it worked.
    [[nodiscard]] std::expected<radio::RadioHealth, api::PortFailure> run(
        const radio::RadioCommand& command) const;

    /// The list the radio holds now, if any.
    [[nodiscard]] std::expected<std::optional<radio::ServiceList>,
                                api::PortFailure>
    heldList() const;

    /// The held list, loaded first when it is missing or empty.
    [[nodiscard]] std::expected<std::optional<radio::ServiceList>,
                                api::PortFailure>
    loadedList() const;

    IRadioCommandQueue& queue_;
    const radio::IRadioHealthSource& health_;
};

}  // namespace radio_api
