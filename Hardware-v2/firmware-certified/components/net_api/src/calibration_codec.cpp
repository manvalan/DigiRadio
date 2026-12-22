// uses-cert: stamp-file GOLD 02BD-A386-5CC2-41D4
/// @file
/// The calibration bodies of the app contract.

#include "api/calibration_codec.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "band_tokens.hpp"
#include "json_bounded.hpp"

namespace api {

namespace {

/// The band of the body, FM when it names none.
// uses-cert: stamp GOLD 3A3B-3849-522B-F478
std::expected<TunerBand, ApiError> bandOf(const JsonObject& body)
{
    const auto token = body.text(keys::kBand);
    if (!token && token.error() == ApiError::MissingField) {
        return TunerBand::Fm;
    }
    if (!token) {
        return std::unexpected(token.error());
    }
    if (token->empty()) {
        return TunerBand::Fm;
    }
    const auto band = bandOfToken(*token);
    if (!band) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return *band;
}

/// The antenna setting of the body.
// uses-cert: stamp GOLD EA29-3731-29EE-D08B
std::expected<AntennaCap, ApiError> capOf(const JsonObject& body)
{
    const auto number = integerWithin(body, keys::kAntcap, kAntcapRange);
    if (!number) {
        return std::unexpected(number.error());
    }
    return AntennaCap::make(core::Id<AntennaCapTag>{
                                static_cast<std::uint8_t>(*number)})
        .transform_error(
            [](core::RangeError) { return ApiError::OutOfRange; });
}

/// The whole calibration of a body.
// uses-cert: stamp GOLD E2FD-49F1-7861-BC14
std::expected<AntennaCalibration, ApiError> calibrationOf(
    const JsonObject& body)
{
    const auto cap = capOf(body);
    if (!cap) {
        return std::unexpected(cap.error());
    }
    return bandOf(body).transform([&cap](TunerBand band) {
        return AntennaCalibration{band, *cap};
    });
}

/// The word of each restore outcome, in the order of RestoreOutcome.
constexpr std::array kRestoreWords{tokens::kRestoreOk, tokens::kRestoreFailed,
                                   tokens::kRestoreNone};

/// A frequency of a station; OutOfRange outside the FM range.
// uses-cert: stamp GOLD ACDD-8F43-5E89-BCCE
std::expected<core::Frequency<core::kHz>, ApiError> stationOf(
    const JsonObject& body, std::string_view name)
{
    return integerWithin(body, name, kFmKhzRange)
        .transform([](std::int64_t khz) {
            return core::Frequency<core::kHz>{
                static_cast<core::Frequency<core::kHz>::Rep>(khz)};
        });
}

/// The request with the second station of the body, when it states one.
// uses-cert: stamp GOLD 594D-B804-9FBC-52C6
std::expected<CrystalMeasureRequest, ApiError> withSecond(
    const JsonObject& body, CrystalMeasureRequest request)
{
    const auto second = stationOf(body, keys::kSecondFrequencyKhz);
    if (second) {
        request.second = *second;
    } else if (second.error() != ApiError::MissingField) {
        return std::unexpected(second.error());
    }
    return request;
}

/// The request with the policy of the body, when it states one.
// uses-cert: stamp GOLD BE17-F716-A6A8-37DF
std::expected<CrystalMeasureRequest, ApiError> withPolicy(
    const JsonObject& body, CrystalMeasureRequest request)
{
    const auto interrupt = body.boolean(keys::kInterrupt);
    if (interrupt) {
        request.policy = *interrupt ? ListeningPolicy::Interrupt
                                    : ListeningPolicy::Keep;
    } else if (interrupt.error() != ApiError::MissingField) {
        return std::unexpected(interrupt.error());
    }
    return request;
}

/// The whole request of a measure.
// uses-cert: stamp GOLD 946F-3F0C-4CFF-EF86
std::expected<CrystalMeasureRequest, ApiError> measureOf(
    const JsonObject& body)
{
    const auto first = stationOf(body, keys::kFrequencyKhz);
    if (!first) {
        return std::unexpected(first.error());
    }
    return withSecond(body, {.first = *first, .second = {}})
        .and_then([&body](const CrystalMeasureRequest& request) {
            return withPolicy(body, request);
        });
}

/// Adds the three values of a crystal calibration.
// uses-cert: stamp GOLD 9261-64D6-A4C1-60C3
void addChange(JsonBuilder& body, const CrystalChange& change)
{
    body.addUnsigned(keys::kIbias, change.bias.value().value());
    body.addUnsigned(keys::kCtun, change.trim.value().value());
    body.addSigned(keys::kXtalFreqHz, change.frequency.value().value());
}

/// The setting of a member; OutOfRange outside what the setting takes.
template <typename Range>
// uses-cert: stamp GOLD 2DAE-3E1B-519E-2C14
auto settingOf(const JsonObject& body, std::string_view name)
{
    using Value = std::remove_cv_t<decltype(Range::kMin)>;
    using Setting = core::Bounded<Value, Range>;
    const IntegerRange range{Range::kMin.value(), Range::kMax.value()};
    return integerWithin(body, name, range)
        .and_then([](std::int64_t number) -> std::expected<Setting, ApiError> {
            return Setting::make(
                       Value{static_cast<typename Value::Rep>(number)})
                .transform_error(
                    [](core::RangeError) { return ApiError::OutOfRange; });
        });
}

/// The three values of a body that must hold them all.
// uses-cert: stamp GOLD E16E-608A-2CDF-CB18
std::expected<CrystalChange, ApiError> changeOf(const JsonObject& body)
{
    const auto frequency =
        settingOf<CrystalFrequencySettingRange>(body, keys::kXtalFreqHz);
    const auto bias =
        settingOf<CrystalBiasSettingRange>(body, keys::kIbias);
    const auto trim = settingOf<CrystalTrimSettingRange>(body, keys::kCtun);
    if (!frequency || !bias || !trim) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return CrystalChange{*frequency, *bias, *trim};
}

}  // namespace

// uses-cert: stamp GOLD EBBF-31C9-D19B-4E0A
std::expected<AntennaCalibration, ApiError> parseAntennaCalibration(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(calibrationOf);
}

// uses-cert: stamp GOLD F072-B13A-14EE-58D0
std::string serializeAntennaSaved(const AntennaCalibration& calibration)
{
    JsonBuilder body;
    body.addText(keys::kStatus, tokens::kSaved);
    body.addText(keys::kBand, tokenOfBand(calibration.band));
    body.addUnsigned(keys::kAntcap, calibration.cap.value().value());
    return body.str();
}

// uses-cert: stamp GOLD F0C3-3540-AB8F-BB21
std::expected<CrystalMeasureRequest, ApiError> parseCrystalMeasure(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(measureOf);
}

// uses-cert: stamp GOLD A56B-AEBB-FEB6-8891
std::string serializeCrystalProposal(const CrystalProposalView& proposal)
{
    JsonBuilder body;
    body.addText(keys::kStatus, tokens::kMeasured);
    body.addSigned(keys::kFreqoffPpm, proposal.offset.value());
    body.addUnsigned(keys::kStations,
                     static_cast<std::uint64_t>(proposal.stations));
    body.addBool(keys::kUnchanged, JsonBool{proposal.change ==
                                            ProposalChange::Unchanged});
    body.addText(keys::kRestore, kRestoreWords.at(static_cast<std::size_t>(
                                     proposal.restore)));
    addChange(body, proposal.proposed);
    return body.str();
}

// uses-cert: stamp GOLD 7305-45D8-FEC4-5C58
std::expected<CrystalChange, ApiError> parseCrystalChange(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(changeOf);
}

// uses-cert: stamp GOLD 5786-A31C-3820-D5A7
std::string serializeCrystalApplied(const CrystalAppliedView& applied)
{
    JsonBuilder body;
    body.addText(keys::kStatus, tokens::kRecalibrated);
    addChange(body, applied.applied);
    body.addBool(keys::kPersisted, JsonBool{applied.persisted ==
                                            PersistOutcome::Persisted});
    return body.str();
}

}  // namespace api
