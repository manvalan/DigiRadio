// uses-cert: stamp-file GOLD 6FEB-9051-A8EB-560D
/// @file
/// Reads a partial change of the DSP features.
#include <algorithm>
#include <cstddef>

#include "api/api_constants.hpp"
#include "api/dsp_features_codec.hpp"
#include "api/json_reader.hpp"

namespace api {
namespace {

/// A number inside the range of its type.
template <typename Value>
// uses-cert: stamp GOLD EB18-542F-DD8D-1C47
std::expected<Value, ApiError> checked(double number)
{
    return Value::make(number).transform_error(
        [](core::RangeError) { return ApiError::OutOfRange; });
}

/// The value of a read, when there is one.
template <typename Value>
// uses-cert: stamp GOLD 28E1-8B1A-72C7-7412
std::optional<Value> presentIn(const std::expected<Value, ApiError>& read)
{
    if (!read) {
        return std::nullopt;
    }
    return *read;
}

/// The test signal of its name.
// uses-cert: stamp GOLD 088E-5C35-FD89-E12A
std::expected<TestSignal, ApiError> signalNamed(const std::string& name)
{
    const auto& names = feature_keys::kSignalNames;
    const auto found = std::ranges::find(names, name);
    if (found == names.end()) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return static_cast<TestSignal>(found - names.begin());
}

/// Reads optional members and remembers whether one of them was wrong.
// uses-cert: stamp GOLD DD9C-EAED-02AA-A318
class OptionalReader {
public:
    /// Reads the body, which must outlive the reader.
    // uses-cert: stamp GOLD 2339-6684-DB84-73A8
    explicit OptionalReader(const JsonObject& body) : body_(body) {}

    /// A number of the type, when the member is there.
    template <typename Value>
    // uses-cert: stamp GOLD 8A5C-4EEC-B20C-C61E
    std::optional<Value> number(std::string_view key)
    {
        const auto read = body_.decimal(key).and_then(checked<Value>);
        note(read);
        return presentIn(read);
    }

    /// A switch, when the member is there.
    // uses-cert: stamp GOLD 4536-78F9-4AA5-3848
    std::optional<SwitchState> flag(std::string_view key)
    {
        const auto read = body_.boolean(key);
        note(read);
        if (!read) {
            return std::nullopt;
        }
        return *read ? SwitchState::On : SwitchState::Off;
    }

    /// The test signal, when the member is there.
    // uses-cert: stamp GOLD FABD-A526-42FD-2B1A
    std::optional<TestSignal> signal()
    {
        const auto read =
            body_.text(feature_keys::kTest).and_then(signalNamed);
        note(read);
        return presentIn(read);
    }

    /// Whether a member that is there was wrong.
    // uses-cert: stamp GOLD B862-2319-4E39-61F0
    [[nodiscard]] bool failed() const { return failed_; }

private:
    /// Remembers a member that is there and could not be read.
    template <typename Value>
    // uses-cert: stamp GOLD 4D9D-4742-9FAA-CC65
    void note(const std::expected<Value, ApiError>& read)
    {
        if (!read && read.error() != ApiError::MissingField) {
            failed_ = true;
        }
    }

    const JsonObject& body_;
    bool failed_ = false;
};

/// The members of the image.
// uses-cert: stamp GOLD 0036-689C-B41E-9D13
StageChange stageOf(OptionalReader& read)
{
    return {read.number<Balance>(feature_keys::kBalance),
            read.number<StereoWidth>(feature_keys::kWidth),
            read.flag(feature_keys::kMono),
            read.number<ToslinkDelay>(feature_keys::kToslinkDelayMs)};
}

/// The members of the colour.
// uses-cert: stamp GOLD 9C33-CCEC-AE42-3D06
ToneChange toneOf(OptionalReader& read)
{
    return {read.flag(feature_keys::kLoudness),
            read.flag(feature_keys::kNightMode),
            read.flag(feature_keys::kBassEnhancer),
            read.number<BassIntensity>(feature_keys::kBassIntensity)};
}

/// The members of the dynamics.
// uses-cert: stamp GOLD D18C-42AB-3F68-F43E
DynamicsChange dynamicsOf(OptionalReader& read)
{
    return {read.number<DuckLevel>(feature_keys::kDuckDb),
            read.number<AutoLevelGain>(feature_keys::kAutoLevelMaxGainDb),
            read.flag(feature_keys::kAdaptive),
            read.number<AdaptiveStrength>(feature_keys::kAdaptiveStrength)};
}

/// Fills the trims and the equalizer stages.
// uses-cert: stamp GOLD 571D-C33D-ADB8-28B6
void readBands(OptionalReader& read, DspFeatureChange& change)
{
    for (std::size_t input = 0; input < kTrimInputs; ++input) {
        change.trims[input] =
            read.number<TrimLevel>(feature_keys::kTrims[input]);
    }
    for (std::size_t stage = 0; stage < kEqTailStages; ++stage) {
        const auto& keys = feature_keys::kEqTail[stage];
        change.eq[stage] = {read.number<TailGain>(keys.gain),
                            read.number<TailFrequency>(keys.frequency),
                            read.number<TailQ>(keys.q)};
    }
}

/// The change of an object.
// uses-cert: stamp GOLD 6B78-285C-4541-7717
std::expected<DspFeatureChange, ApiError> changeOf(const JsonObject& body)
{
    OptionalReader read(body);
    DspFeatureChange change{stageOf(read), toneOf(read), dynamicsOf(read)};
    readBands(read, change);
    change.test = read.signal();
    if (read.failed()) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return change;
}

}  // namespace

// uses-cert: stamp GOLD B5F9-88AD-8262-B854
std::expected<DspFeatureChange, ApiError> parseDspFeatureChange(
    std::string_view body)
{
    return JsonReader::parse(body, kDspFeaturesBodyBytes).and_then(changeOf);
}

}  // namespace api
