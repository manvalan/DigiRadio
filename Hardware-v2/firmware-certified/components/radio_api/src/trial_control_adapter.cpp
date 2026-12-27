// uses-cert: stamp-file GOLD 2243-5E10-2D70-1421
/// @file
/// The trial port of the HTTP layer over the queue of the radio task.

#include "radio_api/trial_control_adapter.hpp"

#include <bit>

#include "radio_api/port_failure_map.hpp"
#include "radio_api/reply_budget_constants.hpp"

namespace radio_api {

namespace {

/// The band of the answer, the one the chip runs.
// uses-cert: stamp GOLD AEB3-C0C6-D180-3D7B
api::TunerBand bandOf(const radio::CommandStatus& status) noexcept
{
    return status.health.chip.band == radio::Band::Dab ? api::TunerBand::Dab
                                                       : api::TunerBand::Fm;
}

/// The writes of one band, as the state shows them.
// uses-cert: stamp GOLD 452A-3CD7-0A38-B25B
api::TrialBandWrites writesOf(const radio::TrialOverrides& writes,
                              radio::Band band)
{
    api::TrialBandWrites shown;
    shown.count = writes.count(band);
    for (std::size_t index = 0; index < shown.count; ++index) {
        const radio::Property property = writes.at(band, index);
        shown.items[index] = {
            std::to_underlying(property.id()),
            static_cast<std::uint16_t>(
                std::to_integer<std::uint16_t>(property.value().low()) |
                (std::to_integer<std::uint16_t>(property.value().high())
                 << radio::kBitsPerByte))};
    }
    return shown;
}

/// The 16 bits the radio answered; Unavailable when it answered none.
// uses-cert: stamp GOLD 7623-834B-C042-7557
std::expected<std::uint16_t, api::TrialFault> wordOf(
    const radio::CommandStatus& status)
{
    if (!status.property || !status.property->has_value()) {
        return std::unexpected(api::PortFailure::Unavailable);
    }
    return **status.property;
}

}  // namespace

// uses-cert: stamp GOLD D200-4E03-C8E3-4E1B
TrialControlAdapter::TrialControlAdapter(
    IRadioCommandQueue& queue, const core::IMonotonicClock& clock) noexcept
    : queue_(queue), clock_(clock)
{
}

// uses-cert: stamp GOLD C629-9402-9642-FBF4
std::expected<api::TrialProperty, api::TrialFault> TrialControlAdapter::read(
    std::uint16_t address)
{
    return run(radio::command::ReadProperty{
                   radio::PropertyAddress::readable(address)})
        .and_then(wordOf)
        .transform([address](std::uint16_t value) {
            return api::TrialProperty{address, value};
        });
}

// uses-cert: stamp GOLD E8F3-7F3F-E87B-0535
std::expected<api::TrialWrite, api::TrialFault> TrialControlAdapter::write(
    api::TrialProperty property)
{
    const auto address = radio::PropertyAddress::writable(property.address);
    if (!address) {
        return std::unexpected(api::TrialRefusal::Protected);
    }
    return keep(*address, radio::PropertyWord(property.value));
}

// uses-cert: stamp GOLD 1E30-B7D7-1CEF-7981
std::expected<std::int16_t, api::TrialFault> TrialControlAdapter::testRssi()
{
    return run(radio::command::ReadTestRssi{})
        .and_then(wordOf)
        .transform([](std::uint16_t bits) {
            return std::bit_cast<std::int16_t>(bits);
        });
}

// uses-cert: stamp GOLD 137D-82B6-4618-4CF9
std::expected<void, api::TrialFault> TrialControlAdapter::factory()
{
    return run(radio::command::ForgetWrites{})
        .transform([this](const radio::CommandStatus&) { copy_.clear(); });
}

// uses-cert: stamp GOLD 94E4-A782-FF71-11AC
api::TrialState TrialControlAdapter::state() const
{
    return {writesOf(copy_, radio::Band::Fm),
            writesOf(copy_, radio::Band::Dab)};
}

std::expected<radio::CommandStatus, api::TrialFault>
// uses-cert: stamp GOLD F6A8-724E-B6EE-906F
TrialControlAdapter::run(const radio::command::ChipProperty& request)
{
    const auto answer =
        queue_.submit(request, clock_.now() + kTuneReplyBudget);
    if (!answer) {
        return std::unexpected(portFailureOf(answer.error()));
    }
    if (answer->property && !answer->property->has_value()) {
        return std::unexpected(api::TrialRefusal::Full);
    }
    if (!answer->outcome) {
        return std::unexpected(portFailureOf(answer->outcome.error()));
    }
    return *answer;
}

// uses-cert: stamp GOLD B0B5-39AF-C555-4918
std::expected<api::TrialWrite, api::TrialFault> TrialControlAdapter::keep(
    radio::PropertyAddress address, radio::PropertyWord word)
{
    return run(radio::command::WriteProperty{address, word})
        .transform([&](const radio::CommandStatus& status) {
            const api::TunerBand band = bandOf(status);
            copy_.adopt(band == api::TunerBand::Dab ? radio::Band::Dab
                                                    : radio::Band::Fm,
                        address, word);
            return api::TrialWrite{{address.raw(), word.raw()}, band};
        });
}

}  // namespace radio_api
