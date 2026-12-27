// uses-cert: stamp-file GOLD 6B5B-22E3-2999-AD36
/// @file
/// The tuner port over the queue of the radio task.

#include "radio_api/tuner_control_adapter.hpp"

#include <array>

#include "radio_api/port_failure_map.hpp"
#include "radio_api/tuner_view_map.hpp"

namespace radio_api {

namespace {

/// The capacitor a request asks for, automatic when it asks for none;
/// Rejected past the range of the chip.
// uses-cert: stamp GOLD 533B-2613-3DA0-6222
std::expected<radio::AntennaCapacitor, api::PortFailure> capacitorOf(
    const api::TuneRequest& request, const radio::IAntennaCapStore& antennas)
{
    if (!request.antCap) {
        const radio::Band band = request.band == api::TunerBand::Dab
                                     ? radio::Band::Dab
                                     : radio::Band::Fm;
        return antennas.load(band).value_or(
            radio::AntennaCapacitor::automatic());
    }
    return radio::AntennaCapacitor::make(*request.antCap)
        .transform_error(
            [](radio::RadioError) { return api::PortFailure::Rejected; });
}

/// The command of a tune; Rejected outside the plan of its band.
// uses-cert: stamp GOLD 8503-10E6-2D3B-765C
std::expected<radio::RadioCommand, api::PortFailure> tuneCommandOf(
    const api::TuneRequest& request, radio::TuneOrigin origin,
    radio::AntennaCapacitor capacitor)
{
    if (request.band == api::TunerBand::Fm) {
        const auto fm = radio::FmFrequency::make(core::Frequency<core::kHz>{
            static_cast<std::int32_t>(request.frequencyKhz)});
        if (!fm) {
            return std::unexpected(api::PortFailure::Rejected);
        }
        return radio::command::TuneFm{*fm, origin, capacitor};
    }
    const auto dab = radio::DabChannel::fromIndex(request.freqIndex);
    if (!dab) {
        return std::unexpected(api::PortFailure::Rejected);
    }
    return radio::command::TuneDab{*dab, origin, capacitor};
}

/// The seek in one way, with the time the deadline leaves it.
// uses-cert: stamp GOLD 8135-91F1-35E9-50F6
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
// uses-cert: stamp GOLD 405F-56F5-9352-B140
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
// uses-cert: stamp GOLD 8A4E-2984-3DBB-EDE7
bool isMissing(const std::optional<radio::ServiceList>& list) noexcept
{
    return !list.has_value() || list->services().empty();
}

}  // namespace

// uses-cert: stamp GOLD 2703-5EA7-25DD-1A01
TunerControlAdapter::TunerControlAdapter(
    const TunerAdapterPorts& ports,
    const radio::IAntennaCapStore& antennas,
    const ReplyBudgets& budgets, radio::TuneOrigin origin) noexcept
    : ports_(ports), antennas_(antennas), budgets_(budgets), origin_(origin)
{
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD 6E60-07EA-4CC0-087A
TunerControlAdapter::status() const
{
    return viewOf(ports_.health.health());
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD AFC1-40F0-498D-7036
TunerControlAdapter::tune(const api::TuneRequest& request)
{
    return capacitorOf(request, antennas_)
        .and_then([&](radio::AntennaCapacitor capacitor) {
            return tuneCommandOf(request, origin_, capacitor);
        })
        .and_then([&](const radio::RadioCommand& command) {
            return run(command, deadlineAfter(budgets_.tune));
        })
        .transform([this](const radio::RadioHealth& health) {
            return viewOf(health);
        });
}

// uses-cert: stamp GOLD 9348-E5CE-282B-40FF
std::expected<void, api::PortFailure> TunerControlAdapter::play(
    const api::PlayRequest& request)
{
    const core::Instant<core::ms> deadline = deadlineAfter(budgets_.play);
    const radio::command::StartService start{
        {radio::DabServiceId{request.serviceId},
         radio::DabComponentId{request.componentId}}};
    return ensureList(deadline)
        .and_then([&] { return run(start, deadline); })
        .transform([](const radio::RadioHealth&) {});
}

std::expected<core::Frequency<core::kHz>, api::PortFailure>
// uses-cert: stamp GOLD A1D5-736F-202F-8678
TunerControlAdapter::seek(api::SeekDirection direction,
                          core::Delay<core::ms> within)
{
    return ports_.scans.run(seekRequestOf(direction, within), within)
        .and_then([&](const radio::ScanReport& report) {
            return reachedBy(ports_.scans.source(), report);
        });
}

std::expected<std::vector<api::DabServiceView>, api::PortFailure>
// uses-cert: stamp GOLD 7CC6-D266-F1EB-BC5F
TunerControlAdapter::services() const
{
    const std::optional<radio::ServiceList> list = ports_.services.catalog();
    return serviceViewsOf(list.value_or(radio::ServiceList{}));
}

// uses-cert: stamp GOLD E40B-786D-910E-669C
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

// uses-cert: stamp GOLD C8F6-E1CE-C4F7-3429
core::Instant<core::ms> TunerControlAdapter::deadlineAfter(
    core::Delay<core::ms> budget) const
{
    return ports_.clock.now() + budget;
}

// uses-cert: stamp GOLD DC28-45E7-FB3D-073F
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

// uses-cert: stamp GOLD 3C1F-655C-E61E-3D6A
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
