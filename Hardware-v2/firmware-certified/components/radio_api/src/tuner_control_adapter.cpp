// uses-cert: stamp-file GOLD 2C17-8E01-46BC-7C0B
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
// uses-cert: stamp GOLD 6E62-C78A-193E-06AA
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

// uses-cert: stamp GOLD 6C37-4BE0-9CB9-3F2A
TunerControlAdapter::TunerControlAdapter(
    const TunerAdapterPorts& ports,
    const radio::IAntennaCapStore& antennas) noexcept
    : ports_(ports), antennas_(antennas)
{
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD ADC2-2D82-324C-003A
TunerControlAdapter::status() const
{
    return viewOf(ports_.health.health());
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD 9E86-BC76-87F0-4AD1
TunerControlAdapter::tune(const api::TuneRequest& request)
{
    return capacitorOf(request, antennas_)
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

// uses-cert: stamp GOLD 3C88-6797-FE8B-FB27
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
// uses-cert: stamp GOLD 8156-C4A9-A61B-ABA4
TunerControlAdapter::seek(api::SeekDirection direction,
                          core::Delay<core::ms> within)
{
    return ports_.scans.run(seekRequestOf(direction, within), within)
        .and_then([&](const radio::ScanReport& report) {
            return reachedBy(ports_.scans.source(), report);
        });
}

std::expected<std::vector<api::DabServiceView>, api::PortFailure>
// uses-cert: stamp GOLD FD0B-66F2-E31F-33CA
TunerControlAdapter::services() const
{
    const std::optional<radio::ServiceList> list = ports_.services.catalog();
    return serviceViewsOf(list.value_or(radio::ServiceList{}));
}

// uses-cert: stamp GOLD 03FF-E352-6FE9-1D28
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

// uses-cert: stamp GOLD CB0D-803E-3B63-9A53
core::Instant<core::ms> TunerControlAdapter::deadlineAfter(
    core::Delay<core::ms> budget) const
{
    return ports_.clock.now() + budget;
}

// uses-cert: stamp GOLD F342-0E06-151A-EDD7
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

// uses-cert: stamp GOLD 27A7-B653-1846-A1B1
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
