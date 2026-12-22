// uses-cert: stamp-file GOLD DCF5-BCA7-3B57-BB18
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
// uses-cert: stamp GOLD BC40-D28E-180C-9DB6
std::expected<radio::RadioCommand, api::PortFailure> tuneCommandOf(
    const api::TuneRequest& request, radio::AntennaCapacitor capacitor)
{
    if (request.band == api::TunerBand::Fm) {
        const auto fm = radio::FmFrequency::fromKHz(request.frequencyKhz);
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

// uses-cert: stamp GOLD 2275-B6DC-3AD7-8DA9
TunerControlAdapter::TunerControlAdapter(
    const TunerAdapterPorts& ports) noexcept
    : ports_(ports)
{
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD A9C8-63AF-5A02-4B5F
TunerControlAdapter::status() const
{
    return statusViewOf(ports_.health.health());
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD 40B1-27AF-ECEE-F3A5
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

// uses-cert: stamp GOLD 003A-B43D-7AAE-61AE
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

// uses-cert: stamp GOLD DF9B-BCFA-ADB8-8208
std::expected<std::uint32_t, api::PortFailure> TunerControlAdapter::seek(
    api::SeekDirection)
{
    return std::unexpected(api::PortFailure::Unavailable);
}

std::expected<std::vector<api::DabServiceView>, api::PortFailure>
// uses-cert: stamp GOLD 5807-DEB6-9058-9D5F
TunerControlAdapter::services() const
{
    const std::optional<radio::ServiceList> list = ports_.services.catalog();
    return serviceViewsOf(list.value_or(radio::ServiceList{}));
}

// uses-cert: stamp GOLD 3EC3-12DD-C287-B5EB
radio::Deadline TunerControlAdapter::deadlineAfter(
    radio::WaitMs budget) const
{
    return {ports_.clock.nowMs() + budget.count};
}

// uses-cert: stamp GOLD 6EC6-2F41-2494-1EDA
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

// uses-cert: stamp GOLD 4FD2-6E76-5834-4FC2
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
