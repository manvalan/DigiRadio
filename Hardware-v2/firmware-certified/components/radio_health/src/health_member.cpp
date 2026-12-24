// uses-cert: stamp-file GOLD 818E-AD14-0087-F783
/// @file
/// Fields of the "radio" object, in the order the card shows them.

#include "radio_health/health_member.hpp"

#include <cstdint>
#include <utility>

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "radio/dab_channel.hpp"
#include "radio/radio_error_name.hpp"
#include "radio_health/health_member_constants.hpp"
#include "radio_health/store_member.hpp"
#include "radio_health/store_member_constants.hpp"
#include "radio_health/xtal_member.hpp"
#include "radio_health/xtal_member_constants.hpp"

namespace radio_health {

namespace {

/// Writes the band and whether the chip runs its firmware.
// uses-cert: stamp GOLD F0EA-0B94-0850-FDB2
void addBand(boot::JsonObjectBuilder& json, const radio::RadioBoot& chip)
{
    const std::size_t name =
        chip.band ? std::to_underlying(*chip.band) + 1 : 0;
    json.addText(kBandField, kBandNames[name]);
    json.addLiteral(kBootedField,
                    chip.run == radio::ChipRun::Booted ? boot::kJsonTrue
                                                   : boot::kJsonFalse);
}

/// Writes a number that may be negative.
// uses-cert: stamp GOLD C680-6482-5F5D-FB14
void addSigned(boot::JsonObjectBuilder& json, std::string_view name,
               std::int8_t value)
{
    json.addLiteral(name, std::to_string(value));
}

/// Writes the FM measure.
// uses-cert: stamp GOLD 1457-7DED-D22D-EDA2
void addFm(boot::JsonObjectBuilder& json, const radio::FmSignal& fm)
{
    addSigned(json, kRssiField, fm.rssi.dbuv);
    addSigned(json, kSnrField,
              static_cast<std::int8_t>(fm.snr.value()));
    json.addNumber(kFreqKhzField,
                   static_cast<std::uint64_t>(fm.frequency.value()));
}

/// Writes the name of the tuned channel, when the plan has that index.
// uses-cert: stamp GOLD 62EE-3794-4C54-1491
void addChannel(boot::JsonObjectBuilder& json, const radio::DabLock& lock)
{
    const auto channel = radio::DabChannel::fromIndex(lock.tunedIndex.value());
    if (channel.has_value()) {
        json.addText(kChannelField, channel->name());
    }
}

/// Writes the DAB measure.
// uses-cert: stamp GOLD 3482-6DAE-86C4-027C
void addDab(boot::JsonObjectBuilder& json, const radio::DabSignal& dab)
{
    addSigned(json, kRssiField, dab.levels.rssi.dbuv);
    addSigned(json, kSnrField,
              static_cast<std::int8_t>(dab.levels.snr.value()));
    json.addNumber(kCnrField,
                   static_cast<std::uint64_t>(dab.levels.cnr.value()));
    json.addNumber(kFicQualityField,
                   static_cast<std::uint64_t>(dab.fic.quality.value()));
    json.addNumber(kFicErrorsField, dab.fic.errorCount);
    addChannel(json, dab.lock);
}

/// Writes the measure that belongs to the band of the chip, if any.
// uses-cert: stamp GOLD 7E17-9F72-5D75-D759
void addMeasure(boot::JsonObjectBuilder& json,
                const radio::RadioHealth& health)
{
    if (health.chip.band == radio::Band::Fm && health.fm.has_value()) {
        addFm(json, *health.fm);
    }
    if (health.chip.band == radio::Band::Dab && health.dab.has_value()) {
        addDab(json, *health.dab);
    }
}

/// Writes the last failure by name, when there is one.
// uses-cert: stamp GOLD EADB-AB10-2C2C-FE05
void addError(boot::JsonObjectBuilder& json, const radio::RadioHealth& health)
{
    if (health.lastError.has_value()) {
        json.addText(kErrorField, radio::radioErrorName(*health.lastError));
    }
}

/// Writes the store, when it was inspected.
// uses-cert: stamp GOLD 0622-D75A-B87D-F550
void addStore(boot::JsonObjectBuilder& json, const radio::RadioHealth& health)
{
    if (health.images.has_value()) {
        json.addLiteral(kStoreField, renderStoreMember(*health.images));
    }
}

/// Writes the crystal, when it is known.
// uses-cert: stamp GOLD 4DFD-7DFB-433E-35E3
void addCrystal(boot::JsonObjectBuilder& json,
                const radio::RadioHealth& health)
{
    if (health.crystal.has_value()) {
        json.addLiteral(kXtalField, renderXtalMember(*health.crystal));
    }
}

}  // namespace

// uses-cert: stamp GOLD B7E1-907E-12EC-A3D4
std::string renderRadioMember(const radio::RadioHealth& health)
{
    boot::JsonObjectBuilder json;
    const bool powered = health.analog == radio::AnalogSupply::On;
    json.addLiteral(kAnalogField,
                    powered ? boot::kJsonTrue : boot::kJsonFalse);
    if (powered) {
        addBand(json, health.chip);
        json.addNumber(kBootMsField, health.chip.duration.value());
        addMeasure(json, health);
        addError(json, health);
    }
    addStore(json, health);
    addCrystal(json, health);
    return json.str();
}

}  // namespace radio_health
