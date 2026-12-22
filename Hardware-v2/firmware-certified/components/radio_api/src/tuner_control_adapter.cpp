// uses-cert: stamp-file GOLD EA2D-C9F1-C2E2-0FE3
/// @file
/// The tuner port over the queue of the radio task.

#include "radio_api/tuner_control_adapter.hpp"

#include "radio_api/port_failure_map.hpp"
#include "radio_api/reply_budget_constants.hpp"
#include "radio_api/tuner_view_map.hpp"

namespace radio_api {

namespace {

/// The command of a tune; Rejected outside the plan of its band.
// uses-cert: stamp GOLD 481B-E6EB-066B-9086
std::expected<radio::RadioCommand, api::PortFailure> tuneCommandOf(
    const api::TuneRequest& request)
{
    if (request.band == api::TunerBand::Fm) {
        const auto fm = radio::FmFrequency::fromKHz(request.frequencyKhz);
        if (!fm) {
            return std::unexpected(api::PortFailure::Rejected);
        }
        return radio::command::TuneFm{*fm};
    }
    const auto dab = radio::DabChannel::fromIndex(request.freqIndex);
    if (!dab) {
        return std::unexpected(api::PortFailure::Rejected);
    }
    return radio::command::TuneDab{*dab};
}

/// Whether a list must be read from the ensemble again.
// uses-cert: stamp GOLD 8809-3597-94C8-3CF9
bool isMissing(const std::optional<radio::ServiceList>& list) noexcept
{
    return !list.has_value() || list->services().empty();
}

}  // namespace

// uses-cert: stamp GOLD A22A-13D4-E73D-0B39
TunerControlAdapter::TunerControlAdapter(
    const TunerAdapterPorts& ports) noexcept
    : ports_(ports)
{
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD 1C2B-590D-2FE7-E062
TunerControlAdapter::status() const
{
    return statusViewOf(ports_.health.health());
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD A842-2DCF-186A-29AB
TunerControlAdapter::tune(const api::TuneRequest& request)
{
    return tuneCommandOf(request)
        .and_then([&](const radio::RadioCommand& command) {
            return run(command, deadlineAfter(kTuneReplyBudget));
        })
        .transform(statusViewOf);
}

// uses-cert: stamp GOLD 59B1-4642-1794-C022
std::expected<void, api::PortFailure> TunerControlAdapter::play(
    const api::PlayRequest& request)
{
    const radio::Deadline deadline = deadlineAfter(kPlayReplyBudget);
    const radio::command::StartService start{
        {request.serviceId, request.componentId}};
    return ensureList(deadline)
        .and_then([&] { return run(start, deadline); })
        .transform([](const radio::RadioHealth&) {});
}

std::expected<core::Frequency<core::kHz>, api::PortFailure>
// uses-cert: stamp GOLD 159F-6FB5-0427-F14A
TunerControlAdapter::seek(api::SeekDirection, core::Delay<core::ms>)
{
    return std::unexpected(api::PortFailure::Unavailable);
}

std::expected<std::vector<api::DabServiceView>, api::PortFailure>
// uses-cert: stamp GOLD 653A-6818-B7CE-40DD
TunerControlAdapter::services() const
{
    const std::optional<radio::ServiceList> list = ports_.services.catalog();
    return serviceViewsOf(list.value_or(radio::ServiceList{}));
}

// uses-cert: stamp GOLD 54E3-99FC-97FB-852C
radio::Deadline TunerControlAdapter::deadlineAfter(
    radio::WaitMs budget) const
{
    return {ports_.clock.nowMs() + budget.count};
}

// uses-cert: stamp GOLD CBAC-00F0-EE70-B3AD
std::expected<radio::RadioHealth, api::PortFailure> TunerControlAdapter::run(
    const radio::RadioCommand& command, radio::Deadline deadline)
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

// uses-cert: stamp GOLD 624A-6626-2561-65C1
std::expected<void, api::PortFailure> TunerControlAdapter::ensureList(
    radio::Deadline deadline)
{
    if (!isMissing(ports_.services.catalog())) {
        return {};
    }
    return run(radio::command::LoadServices{}, deadline)
        .transform([](const radio::RadioHealth&) {});
}

}  // namespace radio_api
