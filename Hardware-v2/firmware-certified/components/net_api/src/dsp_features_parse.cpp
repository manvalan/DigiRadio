// uses-cert: stamp-file GOLD 8F20-C43B-1502-4098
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
// uses-cert: stamp GOLD 920F-9E71-0E2F-389B
std::expected<Value, ApiError> checked(double number)
{
    return Value::make(number).transform_error(
        [](core::RangeError) { return ApiError::OutOfRange; });
}

/// The value of a read, when there is one.
template <typename Value>
// uses-cert: stamp GOLD 7AB5-A57A-749D-000A
std::optional<Value> presentIn(const std::expected<Value, ApiError>& read)
{
    if (!read) {
        return std::nullopt;
    }
    return *read;
}

/// The test signal of its name.
// uses-cert: stamp GOLD 6759-1885-D80A-3336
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
// uses-cert: stamp GOLD 4098-1A1D-58B5-088E
class OptionalReader {
public:
    /// Reads the body, which must outlive the reader.
    // uses-cert: stamp GOLD 88B8-9669-240A-F1AF
    explicit OptionalReader(const JsonObject& body) : body_(body) {}

    /// A number of the type, when the member is there.
    template <typename Value>
    // uses-cert: stamp GOLD 285B-715E-D58B-1D3D
    std::optional<Value> number(std::string_view key)
    {
        const auto read = body_.decimal(key).and_then(checked<Value>);
        note(read);
        return presentIn(read);
    }

    /// A switch, when the member is there.
    // uses-cert: stamp GOLD B3E3-78D4-05E0-71A2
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
    // uses-cert: stamp GOLD A41B-7E96-7A0A-CC57
    std::optional<TestSignal> signal()
    {
        const auto read =
            body_.text(feature_keys::kTest).and_then(signalNamed);
        note(read);
        return presentIn(read);
    }

    /// Whether a member that is there was wrong.
    // uses-cert: stamp GOLD 9A32-54A5-4C26-BFCC
    [[nodiscard]] bool failed() const { return failed_; }

private:
    /// Remembers a member that is there and could not be read.
    template <typename Value>
    // uses-cert: stamp GOLD 2837-2A35-07B9-8190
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
// uses-cert: stamp GOLD 2BF8-BE8A-690F-8298
StageChange stageOf(OptionalReader& read)
{
    return {read.number<Balance>(feature_keys::kBalance),
            read.number<StereoWidth>(feature_keys::kWidth),
            read.flag(feature_keys::kMono),
            read.number<ToslinkDelay>(feature_keys::kToslinkDelayMs)};
}

/// The members of the colour.
// uses-cert: stamp GOLD 478C-8C5A-935B-F5F1
ToneChange toneOf(OptionalReader& read)
{
    return {read.flag(feature_keys::kLoudness),
            read.flag(feature_keys::kNightMode),
            read.flag(feature_keys::kBassEnhancer),
            read.number<BassIntensity>(feature_keys::kBassIntensity)};
}

/// The members of the dynamics.
// uses-cert: stamp GOLD 2384-24C8-1EEE-9B90
DynamicsChange dynamicsOf(OptionalReader& read)
{
    return {read.number<DuckLevel>(feature_keys::kDuckDb),
            read.number<AutoLevelGain>(feature_keys::kAutoLevelMaxGainDb),
            read.flag(feature_keys::kAdaptive),
            read.number<AdaptiveStrength>(feature_keys::kAdaptiveStrength)};
}

/// Fills the trims and the equalizer stages.
// uses-cert: stamp GOLD 0192-A223-20B1-8D0B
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
// uses-cert: stamp GOLD 5766-C67E-BCB7-F6F2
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

// uses-cert: stamp GOLD 75F1-E8CB-8F5F-D1EC
std::expected<DspFeatureChange, ApiError> parseDspFeatureChange(
    std::string_view body)
{
    return JsonReader::parse(body, kDspFeaturesBodyBytes).and_then(changeOf);
}

}  // namespace api
