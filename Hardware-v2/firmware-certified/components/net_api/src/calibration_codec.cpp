// uses-cert: stamp-file GOLD 2512-7AC2-D074-0F13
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
// uses-cert: stamp GOLD 764B-3D57-E51C-6611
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
// uses-cert: stamp GOLD 1AE5-EB3C-C7BB-0C7B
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
// uses-cert: stamp GOLD D7ED-F042-403A-50BD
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
// uses-cert: stamp GOLD E1FB-A6D4-D20F-9474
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
// uses-cert: stamp GOLD 2115-795A-A54C-7351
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
// uses-cert: stamp GOLD 88E9-E019-85FE-B186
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
// uses-cert: stamp GOLD 9683-C464-814A-FD08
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
// uses-cert: stamp GOLD 5C37-8353-F350-6A01
void addChange(JsonBuilder& body, const CrystalChange& change)
{
    body.addUnsigned(keys::kIbias, change.bias.value().value());
    body.addUnsigned(keys::kCtun, change.trim.value().value());
    body.addSigned(keys::kXtalFreqHz, change.frequency.value().value());
}

/// The setting of a member; OutOfRange outside what the setting takes.
template <typename Range>
// uses-cert: stamp GOLD FFBA-0F18-D77F-3BFB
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
// uses-cert: stamp GOLD 377A-6A67-8DB9-B3E4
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

// uses-cert: stamp GOLD FB45-6403-DCF1-4246
std::expected<AntennaCalibration, ApiError> parseAntennaCalibration(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(calibrationOf);
}

// uses-cert: stamp GOLD 3A65-883A-8398-592C
std::string serializeAntennaSaved(const AntennaCalibration& calibration)
{
    JsonBuilder body;
    body.addText(keys::kStatus, tokens::kSaved);
    body.addText(keys::kBand, tokenOfBand(calibration.band));
    body.addUnsigned(keys::kAntcap, calibration.cap.value().value());
    return body.str();
}

// uses-cert: stamp GOLD D4B8-0162-5173-2C55
std::expected<CrystalMeasureRequest, ApiError> parseCrystalMeasure(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(measureOf);
}

// uses-cert: stamp GOLD 9629-AC26-77AE-2A33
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

// uses-cert: stamp GOLD 5139-29A6-7A94-EACD
std::expected<CrystalChange, ApiError> parseCrystalChange(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(changeOf);
}

// uses-cert: stamp GOLD FEAB-5C51-A2F8-2BE2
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
