// uses-cert: stamp-file GOLD 1AD8-403C-87A4-034A
/// @file
/// The changes of the v6 mixer the app sends.

#include <array>
#include <cstddef>
#include <string>

#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "api/mixer_keys.hpp"
#include "api/scene_mixer_codec.hpp"
#include "api/sound_v6_keys.hpp"
#include "mixer_json.hpp"
#include "sound_json.hpp"

namespace api {

namespace {

namespace scene = dsp::mixer::scene;

/// What reading one part of the body gives.
using Step = std::expected<void, BodyFailure>;

/// The changes read so far.
using Changes = std::vector<scene::SceneChange>;

/// The strips of a list already read.
using Seen = std::array<bool, dsp::kMixerStripCount>;

/// The level asked, if any.
using Wanted = std::optional<core::Level<core::ddB>>;

/// A kind of strip: its ids and the changes that name one.
// uses-cert: stamp GOLD 6BAC-04C7-FA86-199B
template <typename IdType, typename LevelType, typename MuteType>
struct Kind {
    using Id = IdType;
    using SetLevel = LevelType;
    using SetMute = MuteType;
};

using Inputs = Kind<dsp::MixerInput, scene::SetInputLevel,
                    scene::SetInputMute>;
using Outputs = Kind<dsp::MixerOutput, scene::SetOutputLevel,
                     scene::SetOutputMute>;

/// A number of dB of an entry, to the tenth, if it is there.
// uses-cert: stamp GOLD D7FF-6F83-B394-631B
std::expected<Wanted, ApiError> memberDb(const JsonObject& entry,
                                         std::string_view name)
{
    return optionalOf(entry.decimal(name))
        .transform([](const std::optional<double>& db) {
            return db ? Wanted{levelFromDb(*db)} : Wanted{};
        });
}

/// The three ways an entry may give a level.
// uses-cert: stamp GOLD B017-DF77-284D-828C
struct Levels {
    Wanted both;
    Wanted left;
    Wanted right;
};

/// The level members of an entry.
// uses-cert: stamp GOLD A30D-C9DE-5E75-3D0C
std::expected<Levels, ApiError> levelMembers(const JsonObject& entry)
{
    const auto both = memberDb(entry, keys::kLevelInDb);
    const auto left = memberDb(entry, keys::kLevelLeftDb);
    const auto right = memberDb(entry, keys::kLevelRightDb);
    if (!both || !left || !right) {
        return std::unexpected(!both ? both.error()
                               : !left ? left.error() : right.error());
    }
    return Levels{*both, *left, *right};
}

/// The one level they ask: the two channels are taken only when equal.
// uses-cert: stamp GOLD FD40-1CA8-54C1-66AB
Parsed<Wanted> pairedLevel(const Levels& given)
{
    if (!given.left && !given.right) {
        return given.both;
    }
    if (given.left != given.right) {
        return refused(SoundRefusal::UnpairedLevels);
    }
    if (given.both && given.both != given.left) {
        return std::unexpected(BodyFailure{ApiError::OutOfRange});
    }
    return given.left;
}

/// Adds the level of an entry, if it has one.
template <typename Strip>
// uses-cert: stamp GOLD 6DC0-144D-984A-43C6
Step readLevel(const JsonObject& entry, typename Strip::Id id,
               Changes& changes)
{
    const auto wanted = asBody(levelMembers(entry)).and_then(pairedLevel);
    if (!wanted) {
        return std::unexpected(wanted.error());
    }
    if (!*wanted) {
        return {};
    }
    const auto gain = dsp::mixer::ChannelGain::make(**wanted);
    if (!gain) {
        return refused(SoundRefusal::OutOfRange);
    }
    using Change = typename Strip::SetLevel;
    changes.emplace_back(Change{id, *gain});
    return {};
}

/// Adds the mute of an entry, if it has one.
template <typename Strip>
// uses-cert: stamp GOLD 86FE-1927-F04F-B71E
Step readMute(const JsonObject& entry, typename Strip::Id id,
              Changes& changes)
{
    const auto muted = asBody(optionalOf(entry.boolean(keys::kMuted)));
    if (!muted) {
        return std::unexpected(muted.error());
    }
    if (*muted) {
        using Change = typename Strip::SetMute;
        changes.emplace_back(Change{id,
            **muted ? dsp::MuteState::Muted : dsp::MuteState::Passing});
    }
    return {};
}

/// Adds the change a word member of an output asks, if it is there.
template <typename Change, typename Value>
// uses-cert: stamp GOLD 3462-264A-C50C-C238
Step readWord(const JsonObject& entry, const WordMember& member,
              dsp::MixerOutput id, Changes& changes)
{
    const auto at = asBody(wordOf(entry, member));
    if (!at) {
        return std::unexpected(at.error());
    }
    if (*at) {
        changes.emplace_back(Change{id, static_cast<Value>(**at)});
    }
    return {};
}

/// An input has nothing but level and mute.
// uses-cert: stamp GOLD 480A-1B21-A3AB-5515
Step readExtras(const JsonObject&, dsp::MixerInput, Changes&)
{
    return {};
}

/// Adds routing and power of an output.
// uses-cert: stamp GOLD 5022-442E-F08A-D9C0
Step readExtras(const JsonObject& entry, dsp::MixerOutput id,
                Changes& changes)
{
    using dsp::mixer::OutputPower;
    using dsp::mixer::StereoRouting;
    return readWord<scene::SetOutputRouting, StereoRouting>(
               entry, {keys::kRouting, words::kRoutings}, id, changes)
        .and_then([&] {
            return readWord<scene::SetOutputPower, OutputPower>(
                entry, {keys::kPower, words::kPowers}, id, changes);
        });
}

/// Adds what one entry asks: at least one change.
template <typename Strip>
// uses-cert: stamp GOLD B390-77E1-44CA-D276
Step readEntry(const JsonObject& entry, Seen& seen, Changes& changes)
{
    const std::size_t before = changes.size();
    const auto at = entry.text(keys::kId).and_then(
        [&seen](const std::string& name) {
            return takeStrip<typename Strip::Id>(name, seen);
        });
    if (!at) {
        return std::unexpected(BodyFailure{at.error()});
    }
    const auto id = static_cast<typename Strip::Id>(*at);
    return readLevel<Strip>(entry, id, changes)
        .and_then([&] { return readMute<Strip>(entry, id, changes); })
        .and_then([&] { return readExtras(entry, id, changes); })
        .and_then([&changes, before]() -> Step {
            if (changes.size() == before) {
                return std::unexpected(BodyFailure{ApiError::MissingField});
            }
            return {};
        });
}

/// Adds what every entry of a list asks.
template <typename Strip>
// uses-cert: stamp GOLD 0E43-A36D-C8B5-80A0
Step readEntries(const JsonArray& list, Changes& changes)
{
    if (list.size() > dsp::kMixerStripCount) {
        return std::unexpected(BodyFailure{ApiError::OutOfRange});
    }
    Seen seen{};
    Step step;
    for (std::size_t at = 0; at < list.size() && step; ++at) {
        step = asBody(list.object(at)).and_then(
            [&](const JsonObject& entry) {
                return readEntry<Strip>(entry, seen, changes);
            });
    }
    return step;
}

/// Adds the changes of the list of that name; an absent one asks nothing.
template <typename Strip>
// uses-cert: stamp GOLD 6585-3F58-5F74-FFF3
Step readList(const JsonObject& body, std::string_view name,
              Changes& changes)
{
    const auto list = body.array(name);
    if (list) {
        return readEntries<Strip>(*list, changes);
    }
    if (list.error() == ApiError::MissingField) {
        return {};
    }
    return std::unexpected(BodyFailure{list.error()});
}

/// Every change of a body: at least one.
// uses-cert: stamp GOLD C360-8918-6560-78E1
Parsed<Changes> changesOf(const JsonObject& body)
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
        return std::unexpected(BodyFailure{ApiError::MissingField});
    }
    return changes;
}

}  // namespace

// uses-cert: stamp GOLD 96CC-B1E0-FB97-D7AD
Parsed<std::vector<dsp::mixer::scene::SceneChange>> parseSceneChanges(
    std::string_view body)
{
    return asBody(JsonReader::parse(body)).and_then(changesOf);
}

}  // namespace api
