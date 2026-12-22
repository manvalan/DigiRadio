// uses-cert: stamp-file GOLD 8689-D64A-C51D-5AE4
/// @file
/// The tuner port over the queue of the radio task.

#include "radio_api/tuner_control_adapter.hpp"

#include "api/api_constants.hpp"
#include "radio_api/port_failure_map.hpp"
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

// uses-cert: stamp GOLD DE49-A0D2-9E8D-DEA9
TunerControlAdapter::TunerControlAdapter(
    IRadioCommandQueue& queue,
    const radio::IRadioHealthSource& health) noexcept
    : queue_(queue), health_(health)
{
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD 2FBA-9986-AEA3-029C
TunerControlAdapter::status() const
{
    return statusViewOf(health_.health());
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD B332-756A-93C9-3652
TunerControlAdapter::tune(const api::TuneRequest& request)
{
    return tuneCommandOf(request)
        .and_then([&](const radio::RadioCommand& command) {
            return run(command);
        })
        .transform(statusViewOf);
}

// uses-cert: stamp GOLD 573D-C1CD-A1A6-C1C7
std::expected<void, api::PortFailure> TunerControlAdapter::play(
    const api::PlayRequest& request)
{
    const auto list = loadedList();
    if (!list) {
        return std::unexpected(list.error());
    }
    const radio::command::StartService start{
        {request.serviceId, request.componentId}};
    return run(start).transform([](const radio::RadioHealth&) {});
}

// uses-cert: stamp GOLD 6695-5952-B471-9803
std::expected<std::uint32_t, api::PortFailure> TunerControlAdapter::seek(
    api::SeekDirection)
{
    return std::unexpected(api::PortFailure::Unavailable);
}

std::expected<std::vector<api::DabServiceView>, api::PortFailure>
// uses-cert: stamp GOLD 2F1D-2F12-CBCA-26AB
TunerControlAdapter::services() const
{
    return loadedList().transform(
        [](const std::optional<radio::ServiceList>& list) {
            return serviceViewsOf(*list);
        });
}

// uses-cert: stamp GOLD 4165-CC6B-0479-AC4C
std::expected<radio::RadioHealth, api::PortFailure> TunerControlAdapter::run(
    const radio::RadioCommand& command) const
{
    const auto answer = queue_.submit(command, api::kPortReplyTimeoutMs);
    if (!answer) {
        return std::unexpected(portFailureOf(answer.error()));
    }
    if (!answer->outcome) {
        return std::unexpected(portFailureOf(answer->outcome.error()));
    }
    return answer->health;
}

std::expected<std::optional<radio::ServiceList>, api::PortFailure>
// uses-cert: stamp GOLD 820A-DB82-8A57-7066
TunerControlAdapter::heldList() const
{
    const auto list = queue_.services(api::kPortReplyTimeoutMs);
    if (!list) {
        return std::unexpected(portFailureOf(list.error()));
    }
    return *list;
}

std::expected<std::optional<radio::ServiceList>, api::PortFailure>
// uses-cert: stamp GOLD A434-4F98-E1E4-D2C2
TunerControlAdapter::loadedList() const
{
    auto held = heldList();
    if (!held || !isMissing(*held)) {
        return held;
    }
    const auto loaded = run(radio::command::LoadServices{});
    if (!loaded) {
        return std::unexpected(loaded.error());
    }
    held = heldList();
    if (held && !held->has_value()) {
        return std::unexpected(api::PortFailure::Unavailable);
    }
    return held;
}

}  // namespace radio_api
