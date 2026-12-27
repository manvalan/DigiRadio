// uses-cert: stamp-file GOLD 5236-879B-0E5C-32AA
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

/// A level of the radio in whole dB, as the trial shows it.
// uses-cert: stamp GOLD 2031-0ADA-2892-961B
std::int16_t dbOf(core::Level<core::dB> level) noexcept
{
    return static_cast<std::int16_t>(level.value());
}

/// Every field of DAB_DIGRAD_STATUS.
// uses-cert: stamp GOLD 94CF-FDD4-3F63-0447
api::TrialDabSignal dabOf(const radio::DabSignal& dab)
{
    return {{dab.levels.rssi.dbuv, dbOf(dab.levels.snr),
             dbOf(dab.levels.cnr)},
            {static_cast<std::uint16_t>(dab.fic.quality.value()),
             dab.fic.errorCount, dab.fic.errors},
            {dab.lock.acquisition == radio::Acquisition::Acquired,
             dab.lock.validity == radio::SignalValidity::Valid,
             dab.lock.fastDetect, dab.lock.tunedIndex.value()}};
}

/// Every field of FM_RSQ_STATUS.
// uses-cert: stamp GOLD 45E1-A43A-510C-8552
api::TrialFmSignal fmOf(const radio::FmSignal& fm)
{
    return {{fm.rssi.dbuv, dbOf(fm.snr), 0},
            static_cast<std::int32_t>(fm.freqOffset.value()),
            fm.multipath,
            fm.validity == radio::SignalValidity::Valid};
}

/// The signal of the health the radio answered.
// uses-cert: stamp GOLD DE3A-4632-96BA-7D7D
api::TrialSignal signalOf(const radio::CommandStatus& status)
{
    return {status.health.dab.transform(dabOf),
            status.health.fm.transform(fmOf)};
}

}  // namespace

// uses-cert: stamp GOLD 75F5-89D9-82D7-74AF
TrialControlAdapter::TrialControlAdapter(
    IRadioCommandQueue& queue, const core::IMonotonicClock& clock) noexcept
    : queue_(queue), clock_(clock)
{
}

// uses-cert: stamp GOLD 0A99-E9DB-1D5C-2342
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

// uses-cert: stamp GOLD 18F9-F18C-DC72-0EA5
std::expected<api::TrialWrite, api::TrialFault> TrialControlAdapter::write(
    api::TrialProperty property)
{
    const auto address = radio::PropertyAddress::writable(property.address);
    if (!address) {
        return std::unexpected(api::TrialRefusal::Protected);
    }
    return keep(*address, radio::PropertyWord(property.value));
}

// uses-cert: stamp GOLD 21D1-D008-B921-4347
std::expected<std::int16_t, api::TrialFault> TrialControlAdapter::testRssi()
{
    return run(radio::command::ReadTestRssi{})
        .and_then(wordOf)
        .transform([](std::uint16_t bits) {
            return std::bit_cast<std::int16_t>(bits);
        });
}

// uses-cert: stamp GOLD CD6E-B37B-20BF-5F11
std::expected<void, api::TrialFault> TrialControlAdapter::factory()
{
    return run(radio::command::ForgetWrites{})
        .transform([this](const radio::CommandStatus&) { copy_.clear(); });
}

// uses-cert: stamp GOLD B288-16D7-CDB0-B5A6
api::PropertyTrialState TrialControlAdapter::state() const
{
    return {writesOf(copy_, radio::Band::Fm),
            writesOf(copy_, radio::Band::Dab)};
}

// uses-cert: stamp GOLD 34C7-385B-9180-3820
std::expected<api::TrialSignal, api::TrialFault> TrialControlAdapter::signal()
{
    return run(radio::command::Refresh{}).transform(signalOf);
}

std::expected<radio::CommandStatus, api::TrialFault>
// uses-cert: stamp GOLD CCC5-8C69-F1CC-2847
TrialControlAdapter::run(const radio::RadioCommand& request)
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

// uses-cert: stamp GOLD 9CD1-C296-BC9D-B0A3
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
