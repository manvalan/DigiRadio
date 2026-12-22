// uses-cert: stamp-file GOLD 419C-5876-3E88-0148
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

// uses-cert: stamp GOLD F9B9-70B9-D03C-3B55
TunerControlAdapter::TunerControlAdapter(
    const TunerAdapterPorts& ports) noexcept
    : ports_(ports)
{
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD 0AAF-E9C0-A0D1-541D
TunerControlAdapter::status() const
{
    return statusViewOf(ports_.health.health());
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD E2A5-23D7-7EDD-B2DD
TunerControlAdapter::tune(const api::TuneRequest& request)
{
    return capacitorOf(request)
        .and_then([&](radio::AntennaCapacitor capacitor) {
            return tuneCommandOf(request, capacitor);
        })
        .and_then([&](const radio::RadioCommand& command) {
            return run(command, deadlineAfter(kTuneReplyBudget));
        })
        .transform(statusViewOf);
}

// uses-cert: stamp GOLD 010D-CB7B-D93A-55FF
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

std::expected<core::Frequency<core::kHz>, api::PortFailure>
// uses-cert: stamp GOLD F341-78E6-C701-622F
TunerControlAdapter::seek(api::SeekDirection)
{
    return std::unexpected(api::PortFailure::Unavailable);
}

std::expected<std::vector<api::DabServiceView>, api::PortFailure>
// uses-cert: stamp GOLD FEC7-7A99-8CFA-5296
TunerControlAdapter::services() const
{
    const std::optional<radio::ServiceList> list = ports_.services.catalog();
    return serviceViewsOf(list.value_or(radio::ServiceList{}));
}

// uses-cert: stamp GOLD 94C4-6DFD-A86B-847A
core::Instant<core::ms> TunerControlAdapter::deadlineAfter(
    core::Delay<core::ms> budget) const
{
    return ports_.clock.now() + budget;
}

// uses-cert: stamp GOLD 809E-6F6A-DA0D-952B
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

// uses-cert: stamp GOLD 63C0-BDB8-5651-3FA2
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
