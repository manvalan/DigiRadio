// uses-cert: stamp-file GOLD 346A-2225-94F9-C2B7
/// @file
/// The tuner port over the queue of the radio task.

#include "radio_api/tuner_control_adapter.hpp"

#include <array>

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

/// The seek in one way, with the time the deadline leaves it.
// uses-cert: stamp GOLD 4599-2D0A-E7AE-A28B
radio::ScanRequest seekRequestOf(api::SeekDirection direction,
                                 core::Delay<core::ms> deadline)
{
    const auto way = direction == api::SeekDirection::Up
                         ? radio::SeekWay::Up
                         : radio::SeekWay::Down;
    return {.kind = radio::ScanKind::Seek,
            .way = way,
            .budget = deadline - kScanReplyMargin};
}

/// The frequency a seek stopped on; TuneFailed when it did not.
// uses-cert: stamp GOLD A10B-6282-1F8A-CE79
std::expected<core::Frequency<core::kHz>, api::PortFailure> reachedBy(
    const radio::IScanSource& source, const radio::ScanReport& report)
{
    std::array<std::optional<radio::FoundFm>, 1> found{};
    if (report.state != radio::ScanState::Done ||
        source.copyFm(0, found) == 0) {
        return std::unexpected(api::PortFailure::TuneFailed);
    }
    return found.front()->frequency.frequency();
}

/// Whether a list must be read from the ensemble again.
// uses-cert: stamp GOLD 8809-3597-94C8-3CF9
bool isMissing(const std::optional<radio::ServiceList>& list) noexcept
{
    return !list.has_value() || list->services().empty();
}

}  // namespace

// uses-cert: stamp GOLD 6BA8-8F90-E4C6-1FC1
TunerControlAdapter::TunerControlAdapter(
    const TunerAdapterPorts& ports) noexcept
    : ports_(ports)
{
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD B228-0485-D889-E220
TunerControlAdapter::status() const
{
    return viewOf(ports_.health.health());
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD 155D-8402-805E-0FAF
TunerControlAdapter::tune(const api::TuneRequest& request)
{
    return capacitorOf(request)
        .and_then([&](radio::AntennaCapacitor capacitor) {
            return tuneCommandOf(request, capacitor);
        })
        .and_then([&](const radio::RadioCommand& command) {
            return run(command, deadlineAfter(kTuneReplyBudget));
        })
        .transform([this](const radio::RadioHealth& health) {
            return viewOf(health);
        });
}

// uses-cert: stamp GOLD C87E-EE2D-6BD8-4161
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
// uses-cert: stamp GOLD 1320-6F7B-0888-37F8
TunerControlAdapter::seek(api::SeekDirection direction,
                          core::Delay<core::ms> within)
{
    return ports_.scans.run(seekRequestOf(direction, within), within)
        .and_then([&](const radio::ScanReport& report) {
            return reachedBy(ports_.scans.source(), report);
        });
}

std::expected<std::vector<api::DabServiceView>, api::PortFailure>
// uses-cert: stamp GOLD 42A4-FFD2-CE01-96CF
TunerControlAdapter::services() const
{
    const std::optional<radio::ServiceList> list = ports_.services.catalog();
    return serviceViewsOf(list.value_or(radio::ServiceList{}));
}

// uses-cert: stamp GOLD 7D8D-4EF4-E83E-1A38
api::TunerStatusView TunerControlAdapter::viewOf(
    const radio::RadioHealth& health) const
{
    api::TunerStatusView view = statusViewOf(health);
    addProgramme(view, ports_.programme.metadata());
    if (view.fm) {
        view.fm->rds = rdsViewOf(ports_.rds.snapshot());
    }
    return view;
}

// uses-cert: stamp GOLD 2BF1-986F-3E22-D75C
core::Instant<core::ms> TunerControlAdapter::deadlineAfter(
    core::Delay<core::ms> budget) const
{
    return ports_.clock.now() + budget;
}

// uses-cert: stamp GOLD BD66-29CC-FD10-2347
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

// uses-cert: stamp GOLD C850-9465-7D96-52E6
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
