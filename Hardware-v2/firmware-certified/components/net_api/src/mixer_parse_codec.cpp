// uses-cert: stamp-file GOLD F1C8-59F7-0815-AFDC
/// @file
/// The changes of the mixer the app sends.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "api/mixer_codec.hpp"
#include "api/mixer_constants.hpp"
#include "api/mixer_keys.hpp"
#include "dsp/mixer_names.hpp"

namespace api {

namespace {

/// What reading one part of the body gives.
using Step = std::expected<void, ApiError>;

/// The changes read so far.
using Changes = std::vector<dsp::MixerChange>;

/// A kind of strip: its ids and the changes that name one.
// uses-cert: stamp GOLD B1DF-C087-697E-98B9
template <typename IdType, typename LevelType, typename MuteType>
struct Kind {
    using Id = IdType;
    using SetLevel = LevelType;
    using SetMute = MuteType;
};

using Inputs = Kind<dsp::MixerInput, dsp::mixer::SetInputLevel,
                    dsp::mixer::SetInputMute>;
using Outputs = Kind<dsp::MixerOutput, dsp::mixer::SetOutputLevel,
                     dsp::mixer::SetOutputMute>;

/// The number of the strip with that name among those not yet read.
template <typename Id>
// uses-cert: stamp GOLD E3A3-2CDE-5BD3-8192
std::expected<std::size_t, ApiError> takeStrip(
    const std::string& name, std::array<bool, dsp::kMixerStripCount>& read)
{
    for (std::size_t at = 0; at < dsp::kMixerStripCount; ++at) {
        if (dsp::nameOf(static_cast<Id>(at)) == name && !read[at]) {
            read[at] = true;
            return at;
        }
    }
    return std::unexpected(ApiError::OutOfRange);
}

/// Adds the level of an entry, if it has one.
template <typename Strip>
// uses-cert: stamp GOLD 1973-C78D-20E4-1389
Step readLevel(const JsonObject& entry, typename Strip::Id id,
               Changes& changes)
{
    const auto db = entry.decimal(keys::kLevelInDb);
    if (db) {
        const auto level = mixerLevelOf({*db});
        if (!level) {
            return std::unexpected(level.error());
        }
        using Change = typename Strip::SetLevel;
        changes.emplace_back(Change{id, *level});
    } else if (db.error() != ApiError::MissingField) {
        return std::unexpected(db.error());
    }
    return {};
}

/// Adds the mute of an entry, if it has one.
template <typename Strip>
// uses-cert: stamp GOLD A10A-542C-23CE-2D51
Step readMute(const JsonObject& entry, typename Strip::Id id,
              Changes& changes)
{
    const auto muted = entry.boolean(keys::kMuted);
    if (muted) {
        using Change = typename Strip::SetMute;
        changes.emplace_back(Change{id,
            *muted ? dsp::MuteState::Muted : dsp::MuteState::Passing});
    } else if (muted.error() != ApiError::MissingField) {
        return std::unexpected(muted.error());
    }
    return {};
}

/// Adds what one entry asks: at least one change.
template <typename Strip>
// uses-cert: stamp GOLD 4CC5-B86D-1224-3AEC
Step readEntry(const JsonObject& entry,
               std::array<bool, dsp::kMixerStripCount>& read,
               Changes& changes)
{
    const std::size_t before = changes.size();
    const auto at = entry.text(keys::kId).and_then([&read](
        const std::string& name) {
        return takeStrip<typename Strip::Id>(name, read);
    });
    if (!at) {
        return std::unexpected(at.error());
    }
    const auto id = static_cast<typename Strip::Id>(*at);
    return readLevel<Strip>(entry, id, changes)
        .and_then([&] { return readMute<Strip>(entry, id, changes); })
        .and_then([&changes, before]() -> Step {
            if (changes.size() == before) {
                return std::unexpected(ApiError::MissingField);
            }
            return {};
        });
}

/// Adds what every entry of a list asks.
template <typename Strip>
// uses-cert: stamp GOLD CC72-E66E-FBEE-E2CA
Step readEntries(const JsonArray& list, Changes& changes)
{
    if (list.size() > dsp::kMixerStripCount) {
        return std::unexpected(ApiError::OutOfRange);
    }
    std::array<bool, dsp::kMixerStripCount> read{};
    Step step;
    for (std::size_t at = 0; at < list.size() && step; ++at) {
        step = list.object(at).and_then([&](const JsonObject& entry) {
            return readEntry<Strip>(entry, read, changes);
        });
    }
    return step;
}

/// Adds the changes of the list of that name; an absent one asks nothing.
template <typename Strip>
// uses-cert: stamp GOLD E3FF-2317-9480-4637
Step readList(const JsonObject& body, std::string_view name,
              Changes& changes)
{
    const auto list = body.array(name);
    if (!list) {
        return list.error() == ApiError::MissingField
            ? Step{}
            : std::unexpected(list.error());
    }
    return readEntries<Strip>(*list, changes);
}

/// Every change of a body: at least one.
// uses-cert: stamp GOLD 5822-0EE2-950B-8FC3
std::expected<Changes, ApiError> changesOf(const JsonObject& body)
{
    Changes changes;
    const auto read = readList<Inputs>(body, keys::kInputs, changes)
        .and_then([&] {
            return readList<Outputs>(body, keys::kOutputs, changes);
        });
    if (!read) {
        return std::unexpected(read.error());
    }
    if (changes.empty()) {
        return std::unexpected(ApiError::MissingField);
    }
    return changes;
}

}  // namespace

// uses-cert: stamp GOLD 74A2-DA00-5578-B5AF
std::expected<core::Level<core::ddB>, ApiError> mixerLevelOf(
    ReadDecibels read)
{
    if (!std::isfinite(read.db)) {
        return std::unexpected(ApiError::OutOfRange);
    }
    using Tenth = core::ddB::Scale;
    const double tenths = std::clamp(read.db * Tenth::den / Tenth::num,
        -kMixerReadBoundDeciDb, kMixerReadBoundDeciDb);
    return core::Level<core::ddB>{
        static_cast<core::Level<core::ddB>::Rep>(std::lround(tenths))};
}

// uses-cert: stamp GOLD 5B16-CD4B-4A0D-217F
std::expected<std::vector<dsp::MixerChange>, ApiError> parseMixerChanges(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(changesOf);
}

}  // namespace api
