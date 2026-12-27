// uses-cert: stamp-file GOLD 684E-5CB7-A613-C440
/// @file
/// The tuner port over the queue of the radio task.

#include "radio_api/tuner_control_adapter.hpp"

#include <array>

#include "radio_api/port_failure_map.hpp"
#include "radio_api/tuner_view_map.hpp"

namespace radio_api {

namespace {

/// The band of the chip a request tunes.
// uses-cert: stamp GOLD F043-D4CF-EF4E-1D4A
radio::Band bandOf(const api::TuneRequest& request) noexcept
{
    return request.band == api::TunerBand::Dab ? radio::Band::Dab
                                               : radio::Band::Fm;
}

/// The capacitor a request asks for: its step, the one saved for the band
/// when it asks for that, automatic otherwise (as seek and scan, R1) and
/// when nothing is saved. Rejected past the range of the chip.
// uses-cert: stamp GOLD 4E77-4845-A7FD-85A4
std::expected<radio::AntennaCapacitor, api::PortFailure> capacitorOf(
    const api::TuneRequest& request, const radio::IAntennaCapStore& antennas)
{
    const std::optional<std::uint8_t> step = request.antenna.step();
    if (step) {
        return radio::AntennaCapacitor::make(*step).transform_error(
            [](radio::RadioError) { return api::PortFailure::Rejected; });
    }
    if (request.antenna.source() == api::AntennaSource::Saved) {
        return antennas.load(bandOf(request))
            .value_or(radio::AntennaCapacitor::automatic());
    }
    return radio::AntennaCapacitor::automatic();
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

}  // namespace

// uses-cert: stamp GOLD AE55-7916-827A-4A42
TunerControlAdapter::TunerControlAdapter(
    const TunerAdapterPorts& ports,
    const radio::IAntennaCapStore& antennas,
    const ReplyBudgets& budgets, radio::TuneOrigin origin) noexcept
    : ports_(ports), antennas_(antennas), budgets_(budgets), origin_(origin)
{
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD 60B2-C597-7E9A-8E7D
TunerControlAdapter::status() const
{
    return viewOf(ports_.health.health());
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD 43C3-25B4-A55B-7748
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

// uses-cert: stamp GOLD A386-67AE-3420-D2B0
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
// uses-cert: stamp GOLD 149C-4B47-EF5C-F89C
TunerControlAdapter::seek(api::SeekDirection direction,
                          core::Delay<core::ms> within)
{
    return ports_.scans.run(seekRequestOf(direction, within), within)
        .and_then([&](const radio::ScanReport& report) {
            return reachedBy(ports_.scans.source(), report);
        });
}

std::expected<std::vector<api::DabServiceView>, api::PortFailure>
// uses-cert: stamp GOLD 1F71-B3C3-C758-5401
TunerControlAdapter::services() const
{
    const std::optional<radio::ServiceList> list = ports_.services.catalog();
    return serviceViewsOf(list.value_or(radio::ServiceList{}));
}

// uses-cert: stamp GOLD 3D9B-B7A6-B57F-4872
api::TunerStatusView TunerControlAdapter::viewOf(
    const radio::RadioHealth& health) const
{
    api::TunerStatusView view = statusViewOf(health);
    view.scanning = ports_.scans.source().report().state ==
                    radio::ScanState::Running;
    addProgramme(view, ports_.programme.metadata());
    if (view.fm) {
        view.fm->rds = rdsViewOf(ports_.rds.snapshot());
    }
    return view;
}

// uses-cert: stamp GOLD F328-A6F6-F2F0-A1A8
core::Instant<core::ms> TunerControlAdapter::deadlineAfter(
    core::Delay<core::ms> budget) const
{
    return ports_.clock.now() + budget;
}

// uses-cert: stamp GOLD 7C97-6C23-A7AB-ED69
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

// uses-cert: stamp GOLD 6742-0DD7-98A4-5671
std::expected<void, api::PortFailure> TunerControlAdapter::ensureList(
    core::Instant<core::ms> deadline)
{
    if (ports_.services.hasServices()) {
        return {};
    }
    return run(radio::command::LoadServices{}, deadline)
        .transform([](const radio::RadioHealth&) {});
}

}  // namespace radio_api
