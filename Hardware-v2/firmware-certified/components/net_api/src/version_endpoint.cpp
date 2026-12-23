// uses-cert: stamp-file GOLD F6B5-E29F-35C7-F2E8
/// @file
/// The version route: gate, two port reads, answer.

#include "api/version_endpoint.hpp"

#include "api/endpoint_answers.hpp"
#include "api/version_codec.hpp"

namespace api {

namespace {

/// The OTA slots, by slot index.
constexpr std::array<core::SlotIndex, boot::kOtaSlotCount> kOtaSlots{
    core::SlotIndex::fixed(core::Id<core::SlotTag>{0}),
    core::SlotIndex::fixed(core::Id<core::SlotTag>{1})};

}  // namespace

// uses-cert: stamp GOLD 5426-BA1F-A7B1-FA23
boot::HttpResponse VersionEndpoint::handle(const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Get, commands::CommandId::Status};
    if (const auto refusal = refusalOf(request, route, ports_.gate)) {
        return *refusal;
    }
    const auto answer = read();
    if (!answer) {
        return portFailureResponse(PortDomain::System, answer.error());
    }
    return okResponse(serializeVersion(*answer, ports_.features.names()));
}

// uses-cert: stamp GOLD 8D46-49F7-30FB-C0C7
std::expected<VersionAnswer, PortFailure> VersionEndpoint::read() const
{
    const auto image = ports_.images.running.current();
    if (!image) {
        return std::unexpected(image.error());
    }
    const auto address = ports_.station.address();
    if (!address) {
        return std::unexpected(address.error());
    }
    const auto safeAp = ports_.safeAp.name();
    if (!safeAp) {
        return std::unexpected(safeAp.error());
    }
    const auto trial = progressOf(*image);
    if (!trial) {
        return std::unexpected(trial.error());
    }
    return VersionAnswer{*image, *address, *safeAp, *trial,
                         ports_.update.site.outcome(),
                         ports_.update.safeNetwork.state(), slotsView()};
}

std::expected<std::optional<TrialProgressView>, PortFailure>
// uses-cert: stamp GOLD F55B-39B4-A8EE-DB89
VersionEndpoint::progressOf(const RunningImageView& image) const
{
    if (image.trial == TrialState::Confirmed) {
        return std::nullopt;
    }
    const auto progress = ports_.trial.progress();
    if (!progress) {
        return std::unexpected(progress.error());
    }
    return *progress;
}

// uses-cert: stamp GOLD EC03-3E01-B49E-12B1
SlotsView VersionEndpoint::slotsView() const
{
    const boot::OriginalImage original = ports_.images.original.known();
    SlotsView view{ports_.images.slots.bootSlot(), {}, original.digest};
    for (const core::SlotIndex slot : kOtaSlots) {
        const std::size_t index = slot.value().value();
        view.slots[index] = {ports_.images.slots.stateOf(slot),
                             original.origins[index]};
    }
    return view;
}

}  // namespace api
