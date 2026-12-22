// uses-cert: stamp-file GOLD C8AD-C6D0-5954-4AA5
/// @file
/// The tuner port over the queue of the radio task.

#include "radio_api/tuner_control_adapter.hpp"

#include "radio_api/port_failure_map.hpp"
#include "radio_api/reply_budget_constants.hpp"
#include "radio_api/tuner_view_map.hpp"

namespace radio_api {

namespace {

/// The capacitor a request asks for, automatic when it asks for none;
/// Rejected past the range of the chip.
// uses-cert: stamp GOLD D54D-902B-4547-E3A9
std::expected<radio::AntennaCapacitor, api::PortFailure> capacitorOf(
    const api::TuneRequest& request)
{
    if (!request.antCap) {
        return radio::AntennaCapacitor::automatic();
    }
    return radio::AntennaCapacitor::make(*request.antCap)
        .transform_error(
            [](radio::RadioError) { return api::PortFailure::Rejected; });
}

/// The command of a tune; Rejected outside the plan of its band.
// uses-cert: stamp GOLD F291-8D87-D881-0A19
std::expected<radio::RadioCommand, api::PortFailure> tuneCommandOf(
    const api::TuneRequest& request, radio::AntennaCapacitor capacitor)
{
    if (request.band == api::TunerBand::Fm) {
        const auto fm = radio::FmFrequency::make(core::Frequency<core::kHz>{
            static_cast<std::int32_t>(request.frequencyKhz)});
        if (!fm) {
            return std::unexpected(api::PortFailure::Rejected);
        }
        return radio::command::TuneFm{*fm, capacitor};
    }
    const auto dab = radio::DabChannel::fromIndex(request.freqIndex);
    if (!dab) {
        return std::unexpected(api::PortFailure::Rejected);
    }
    return radio::command::TuneDab{*dab, capacitor};
}

/// Whether a list must be read from the ensemble again.
// uses-cert: stamp GOLD 8809-3597-94C8-3CF9
bool isMissing(const std::optional<radio::ServiceList>& list) noexcept
{
    return !list.has_value() || list->services().empty();
}

}  // namespace

// uses-cert: stamp GOLD 8B11-FA44-07AD-07A9
TunerControlAdapter::TunerControlAdapter(
    const TunerAdapterPorts& ports) noexcept
    : ports_(ports)
{
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD D9D9-1271-5110-2441
TunerControlAdapter::status() const
{
    return viewOf(ports_.health.health());
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD 74D9-7034-46F0-A1FA
TunerControlAdapter::tune(const api::TuneRequest& request)
{
    return capacitorOf(request)
        .and_then([&](radio::AntennaCapacitor capacitor) {
            return tuneCommandOf(request, capacitor);
        })
        .and_then([&](const radio::RadioCommand& command) {
            return run(command, deadlineAfter(kTuneReplyBudget));
        })
        .transform([this](const radio::RadioHealth& after) {
            return viewOf(after);
        });
}

// uses-cert: stamp GOLD 7AAD-94EE-BAF0-8902
std::expected<void, api::PortFailure> TunerControlAdapter::play(
    const api::PlayRequest& request)
{
    const core::Instant<core::ms> deadline = deadlineAfter(kPlayReplyBudget);
    const radio::command::StartService start{
        {radio::DabServiceId{request.serviceId},
         radio::DabComponentId{request.componentId}}};
    return ensureList(deadline)
        .and_then([&] { return run(start, deadline); })
        .transform([](const radio::RadioHealth&) {});
}

// uses-cert: stamp GOLD F4CE-2A03-E686-2E35
std::expected<std::uint32_t, api::PortFailure> TunerControlAdapter::seek(
    api::SeekDirection)
{
    return std::unexpected(api::PortFailure::Unavailable);
}

std::expected<std::vector<api::DabServiceView>, api::PortFailure>
// uses-cert: stamp GOLD EAAC-6056-EFB5-0BD4
TunerControlAdapter::services() const
{
    const std::optional<radio::ServiceList> list = ports_.services.catalog();
    return serviceViewsOf(list.value_or(radio::ServiceList{}));
}

// uses-cert: stamp GOLD 15F2-10B7-1C48-AB30
api::TunerStatusView TunerControlAdapter::viewOf(
    const radio::RadioHealth& health) const
{
    api::TunerStatusView view = statusViewOf(health);
    if (view.fm) {
        view.fm->rds = rdsViewOf(ports_.programme.snapshot());
    }
    return view;
}

// uses-cert: stamp GOLD 7A3F-340B-6519-A356
core::Instant<core::ms> TunerControlAdapter::deadlineAfter(
    core::Delay<core::ms> budget) const
{
    return ports_.clock.now() + budget;
}

// uses-cert: stamp GOLD 8B0D-F2AB-5CA5-1118
std::expected<radio::RadioHealth, api::PortFailure> TunerControlAdapter::run(
    const radio::RadioCommand& command, core::Instant<core::ms> deadline)
{
    const auto answer = ports_.queue.submit(command, deadline);
    if (!answer) {
        return std::unexpected(portFailureOf(answer.error()));
    }
    if (!answer->outcome) {
        return std::unexpected(portFailureOf(answer->outcome.error()));
    }
    return answer->health;
}

// uses-cert: stamp GOLD 7538-C379-DF29-5387
std::expected<void, api::PortFailure> TunerControlAdapter::ensureList(
    core::Instant<core::ms> deadline)
{
    if (!isMissing(ports_.services.catalog())) {
        return {};
    }
    return run(radio::command::LoadServices{}, deadline)
        .transform([](const radio::RadioHealth&) {});
}

}  // namespace radio_api
