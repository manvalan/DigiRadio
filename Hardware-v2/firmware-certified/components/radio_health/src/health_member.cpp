// uses-cert: stamp-file GOLD B7EC-96CF-0B3B-6932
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

namespace radio_health {

namespace {

/// Writes the band and whether the chip runs its firmware.
// uses-cert: stamp GOLD E81B-387E-7F5C-4CC2
void addBand(boot::JsonObjectBuilder& json, const radio::RadioBoot& chip)
{
    json.addText(kBandField, kBandNames[std::to_underlying(chip.band)]);
    json.addLiteral(kBootedField,
                    chip.booted ? boot::kJsonTrue : boot::kJsonFalse);
}

/// Writes a number that may be negative.
// uses-cert: stamp GOLD C680-6482-5F5D-FB14
void addSigned(boot::JsonObjectBuilder& json, std::string_view name,
               std::int8_t value)
{
    json.addLiteral(name, std::to_string(value));
}

/// Writes the FM measure.
// uses-cert: stamp GOLD CC99-B938-17A1-B8D3
void addFm(boot::JsonObjectBuilder& json, const radio::FmSignal& fm)
{
    addSigned(json, kRssiField, fm.rssiDbuv);
    addSigned(json, kSnrField, fm.snrDb);
    json.addNumber(kFreqKhzField, fm.frequencyKhz);
}

/// Writes the name of the tuned channel, when the plan has that index.
// uses-cert: stamp GOLD 9E04-AD74-8BC7-BA00
void addChannel(boot::JsonObjectBuilder& json, const radio::DabLock& lock)
{
    const auto channel = radio::DabChannel::fromIndex(lock.tunedIndex);
    if (channel.has_value()) {
        json.addText(kChannelField, channel->name());
    }
}

/// Writes the DAB measure.
// uses-cert: stamp GOLD 90DD-D384-D815-152D
void addDab(boot::JsonObjectBuilder& json, const radio::DabSignal& dab)
{
    addSigned(json, kRssiField, dab.levels.rssi);
    addSigned(json, kSnrField, dab.levels.snr);
    json.addNumber(kCnrField, dab.levels.cnr);
    json.addNumber(kFicQualityField, dab.fic.quality);
    json.addNumber(kFicErrorsField, dab.fic.errorCount);
    addChannel(json, dab.lock);
}

/// Writes the measure that belongs to the band of the chip, if any.
// uses-cert: stamp GOLD 6EDE-094C-91C8-A175
void addMeasure(boot::JsonObjectBuilder& json,
                const radio::RadioHealth& health)
{
    if (health.chip.band == radio::RadioBand::Fm && health.fm.has_value()) {
        addFm(json, *health.fm);
    }
    if (health.chip.band == radio::RadioBand::Dab && health.dab.has_value()) {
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
// uses-cert: stamp GOLD 6696-9291-7790-82C6
void addStore(boot::JsonObjectBuilder& json, const radio::RadioHealth& health)
{
    if (health.store.has_value()) {
        json.addLiteral(kStoreField, renderStoreMember(*health.store));
    }
}

/// Writes only the state of the store, when it was inspected.
// uses-cert: stamp GOLD BB59-D1B1-C75B-59ED
void addStoreState(boot::JsonObjectBuilder& json,
                   const radio::RadioHealth& health)
{
    if (health.store.has_value()) {
        json.addText(kStoreField, kStoreStateNames[std::to_underlying(
                                      health.store->state)]);
    }
}

/// Every member, as the web health route shows them.
// uses-cert: stamp GOLD CA5F-583A-3661-E418
std::string renderFull(const radio::RadioHealth& health)
{
    boot::JsonObjectBuilder json;
    json.addLiteral(kAnalogField,
                    health.analog ? boot::kJsonTrue : boot::kJsonFalse);
    if (health.analog) {
        addBand(json, health.chip);
        json.addNumber(kBootMsField, health.chip.durationMs);
        addMeasure(json, health);
        addError(json, health);
    }
    addStore(json, health);
    return json.str();
}

/// The few members that fit the maintenance BLE.
// uses-cert: stamp GOLD CFDA-4633-A5B5-9F4F
std::string renderBrief(const radio::RadioHealth& health)
{
    boot::JsonObjectBuilder json;
    if (health.analog) {
        addBand(json, health.chip);
        addError(json, health);
    } else {
        json.addLiteral(kAnalogField, boot::kJsonFalse);
    }
    addStoreState(json, health);
    return json.str();
}

}  // namespace

// uses-cert: stamp GOLD B47A-5E70-16D8-2790
std::string renderRadioMember(const radio::RadioHealth& health,
                              RadioDetail detail)
{
    return detail == RadioDetail::Full ? renderFull(health)
                                       : renderBrief(health);
}

}  // namespace radio_health
