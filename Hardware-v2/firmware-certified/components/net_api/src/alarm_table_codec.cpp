// uses-cert: stamp-file GOLD 6B67-ED87-4177-F89A
/// @file
/// Reading and writing the alarm table of the app.

#include "api/alarm_table_codec.hpp"

#include <array>
#include <cmath>
#include <span>
#include <utility>

#include "api/alarm_table_constants.hpp"
#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "json_bounded.hpp"
#include "mixer_json.hpp"

namespace api {

namespace {

/// What reading one part of a body gives.
template <typename Value>
using Read = std::expected<Value, AlarmTableFault>;

/// A step that reads members of a row into the row.
using Filler = Read<void> (*)(const JsonObject&, AlarmRow&);

/// The refusal of a body that is not a table.
// uses-cert: stamp GOLD 2C72-D6FA-74BC-DAD0
std::unexpected<AlarmTableFault> unreadable()
{
    return std::unexpected(AlarmTableFault{AlarmRequestFault::Unreadable});
}

/// The value of a member that must be there.
template <typename Value>
// uses-cert: stamp GOLD 80F0-DBD0-81CB-7B53
Read<Value> required(const std::expected<Value, ApiError>& read)
{
    if (!read) {
        return unreadable();
    }
    return *read;
}

/// The value of a member, or the default of the contract when it is absent.
template <typename Value>
// uses-cert: stamp GOLD 0235-DDA7-3760-023E
Read<Value> orDefault(const std::expected<Value, ApiError>& read,
                      Value fallback)
{
    if (!read && read.error() == ApiError::MissingField) {
        return fallback;
    }
    return required(read);
}

/// A whole number of a row, as an int for the alarm types.
// uses-cert: stamp GOLD C77B-2CB3-489B-5B19
Read<int> numberOf(const Read<std::int64_t>& read)
{
    return read.transform(
        [](std::int64_t number) { return static_cast<int>(number); });
}

/// "enabled".
// uses-cert: stamp GOLD 74C2-66EA-67C7-AE17
Read<void> fillState(const JsonObject& entry, AlarmRow& row)
{
    const auto enabled = orDefault(entry.boolean(keys::kEnabled), true);
    if (!enabled) {
        return std::unexpected(enabled.error());
    }
    row.state = *enabled ? svc::AlarmState::Enabled
                         : svc::AlarmState::Disabled;
    return {};
}

/// "action".
// uses-cert: stamp GOLD 194C-513B-AA85-5CDE
Read<void> fillAction(const JsonObject& entry, AlarmRow& row)
{
    const auto action = orDefault(entry.text(alarm_keys::kAction),
                                  std::string(tokens::kOn));
    if (action && *action == tokens::kOn) {
        row.action = svc::AlarmAction::TurnOn;
        return {};
    }
    if (action && *action == tokens::kOff) {
        row.action = svc::AlarmAction::TurnOff;
        return {};
    }
    return unreadable();
}

/// "hour", "minute" and "days".
// uses-cert: stamp GOLD 3AF9-28E6-E9E4-717A
Read<void> fillTime(const JsonObject& entry, AlarmRow& row)
{
    const auto hour =
        numberOf(required(integerWithin(entry, keys::kHour,
                                        kAlarmNumberRange)));
    const auto minute =
        numberOf(required(integerWithin(entry, keys::kMinute,
                                        kAlarmNumberRange)));
    const auto days = numberOf(orDefault(
        integerWithin(entry, alarm_keys::kDays, kAlarmNumberRange),
        std::int64_t{svc::kAllWeekdaysMask}));
    if (!hour || !minute || !days) {
        return unreadable();
    }
    const auto time = svc::AlarmTime::make(*hour, *minute, *days);
    if (!time) {
        return std::unexpected(AlarmTableFault{time.error()});
    }
    row.time = *time;
    return {};
}

/// "source": only a saved station until the web radio exists.
// uses-cert: stamp GOLD 5413-8975-1688-52AC
Read<void> checkSource(const JsonObject& entry, AlarmRow& /*row*/)
{
    const auto source = orDefault(entry.text(keys::kSource),
                                  std::string(alarm_keys::kSourcePreset));
    if (source && *source == alarm_keys::kSourceWeb) {
        return std::unexpected(
            AlarmTableFault{svc::AlarmTableError::WebNotAvailable});
    }
    if (!source || *source != alarm_keys::kSourcePreset) {
        return unreadable();
    }
    return {};
}

/// "preset": none when it is absent.
// uses-cert: stamp GOLD F484-013B-2ACB-FB40
Read<void> fillPreset(const JsonObject& entry, AlarmRow& row)
{
    const auto preset =
        integerWithin(entry, alarm_keys::kPreset, kAlarmPresetRange);
    if (!preset && preset.error() == ApiError::MissingField) {
        return {};
    }
    if (!preset && preset.error() != ApiError::OutOfRange) {
        return unreadable();
    }
    const auto position = preset.transform_error([](ApiError) {
        return svc::AlarmTableError::BadPreset;
    }).and_then([](std::int64_t index) {
        return svc::StationPosition::make(static_cast<std::size_t>(index));
    });
    if (!position) {
        return std::unexpected(AlarmTableFault{position.error()});
    }
    row.preset = *position;
    return {};
}

/// "volume_db": inside the range of the contract, in half decibels.
// uses-cert: stamp GOLD AD15-E0DE-B9A9-5C87
Read<core::Level<core::ddB>> volumeOf(const JsonObject& entry)
{
    const auto db = orDefault(entry.decimal(alarm_keys::kVolumeDb),
                              kAlarmDefaultVolumeDb);
    if (!db) {
        return std::unexpected(db.error());
    }
    const double steps = *db * kAlarmVolumeStepsPerDb;
    const bool inRange = *db >= kAlarmVolumeDbRange.min &&
                         *db <= kAlarmVolumeDbRange.max;
    if (!inRange || std::nearbyint(steps) != steps) {
        return std::unexpected(AlarmTableFault{svc::AlarmError::BadVolume});
    }
    return levelFromDb(*db);
}

/// "volume_db", "duration_min" and "fade_in_s".
// uses-cert: stamp GOLD 385B-C7AE-4D67-85D7
Read<void> fillSound(const JsonObject& entry, AlarmRow& row)
{
    const auto volume = volumeOf(entry);
    const auto duration = numberOf(orDefault(
        integerWithin(entry, alarm_keys::kDurationMin, kAlarmNumberRange),
        std::int64_t{kAlarmDefaultDurationMin}));
    const auto fade = numberOf(orDefault(
        integerWithin(entry, alarm_keys::kFadeInS, kAlarmNumberRange),
        std::int64_t{kAlarmDefaultFadeInS}));
    if (!volume) {
        return std::unexpected(volume.error());
    }
    if (!duration || !fade) {
        return unreadable();
    }
    const auto sound = svc::AlarmSound::make(
        *volume, core::Delay<svc::minute>{*duration},
        core::Delay<core::s>{*fade});
    if (!sound) {
        return std::unexpected(AlarmTableFault{sound.error()});
    }
    row.sound = *sound;
    return {};
}

/// The members every row has, and those only an "on" row has.
constexpr auto kTimeFillers =
    std::to_array<Filler>({fillAction, fillState, fillTime});
constexpr auto kSoundFillers =
    std::to_array<Filler>({checkSource, fillPreset, fillSound});

/// Runs the steps in order and stops at the first refusal.
// uses-cert: stamp GOLD 6E3A-2340-4B51-7A70
Read<void> fillAll(std::span<const Filler> fillers, const JsonObject& entry,
                   AlarmRow& row)
{
    for (const Filler fill : fillers) {
        if (const auto read = fill(entry, row); !read) {
            return read;
        }
    }
    return {};
}

/// One row; the members of the sound are read only for an "on" row.
// uses-cert: stamp GOLD 63D9-2ADE-73C1-C2E2
Read<AlarmRow> rowOf(const JsonObject& entry)
{
    AlarmRow row;
    if (const auto read = fillAll(kTimeFillers, entry, row); !read) {
        return std::unexpected(read.error());
    }
    if (row.action == svc::AlarmAction::TurnOn) {
        if (const auto read = fillAll(kSoundFillers, entry, row); !read) {
            return std::unexpected(read.error());
        }
    }
    return row;
}

/// The rows of "alarms", first to last.
// uses-cert: stamp GOLD 04BD-0119-18CB-E01F
Read<std::vector<AlarmRow>> rowsOf(const JsonArray& list)
{
    std::vector<AlarmRow> rows;
    for (std::size_t at = 0; at < list.size(); ++at) {
        const auto entry = list.object(at);
        if (!entry) {
            return unreadable();
        }
        const auto row = rowOf(*entry);
        if (!row) {
            return std::unexpected(row.error());
        }
        rows.push_back(*row);
    }
    return rows;
}

/// "revision": none when the PUT does not name one.
// uses-cert: stamp GOLD 29A2-DAD2-5517-27BC
Read<std::optional<std::int64_t>> revisionOf(const JsonObject& body)
{
    const auto revision = body.integer(alarm_keys::kRevision);
    return orDefault(revision.transform([](std::int64_t value) {
        return std::optional<std::int64_t>{value};
    }), std::optional<std::int64_t>{});
}

/// "volume_db", whole when it is, else with its half.
// uses-cert: stamp GOLD B742-8255-0E59-22A1
FormattedNumber decibelsOf(core::Level<core::ddB> volume)
{
    return {tenthsInDb(volume).value, NumberStyle::Exact};
}

/// The members of the station and of the sound of an "on" row.
// uses-cert: stamp GOLD F49E-2765-4EBB-E437
void addSound(JsonBuilder& object, const AlarmRow& row)
{
    object.addText(keys::kSource, alarm_keys::kSourcePreset);
    if (row.preset) {
        object.addUnsigned(alarm_keys::kPreset, row.preset->index());
    }
    object.addText(keys::kUrl, "");
    object.addNumber(alarm_keys::kVolumeDb,
                     decibelsOf(row.sound.volume.value()));
    object.addSigned(alarm_keys::kDurationMin,
                     row.sound.duration.value().value());
    object.addSigned(alarm_keys::kFadeInS, row.sound.fadeIn.value().value());
}

/// One row as the app reads it.
// uses-cert: stamp GOLD FA2C-16B4-E1BF-1FAA
JsonBuilder rowObject(const AlarmRow& row)
{
    const bool on = row.action == svc::AlarmAction::TurnOn;
    JsonBuilder object;
    object.addBool(keys::kEnabled,
                   JsonBool{row.state == svc::AlarmState::Enabled});
    object.addText(alarm_keys::kAction, on ? tokens::kOn : tokens::kOff);
    object.addSigned(keys::kHour, row.time.hour.value());
    object.addSigned(keys::kMinute, row.time.minute.value());
    object.addSigned(alarm_keys::kDays, row.time.days.value());
    if (on) {
        addSound(object, row);
    }
    return object;
}

/// "next".
// uses-cert: stamp GOLD FB3D-CE2C-CF42-0353
JsonBuilder nextObject(const NextAlarmView& next)
{
    JsonBuilder object;
    object.addUnsigned(keys::kIndex, next.index);
    object.addSigned(alarm_keys::kInMinutes, next.wait.value());
    return object;
}

}  // namespace

// uses-cert: stamp GOLD 8A53-1D26-D4A6-C59D
std::expected<AlarmTableChange, AlarmTableFault> AlarmTableCodec::parse(
    std::string_view body)
{
    const auto object = JsonReader::parse(body);
    const auto list = object.and_then(
        [](const JsonObject& table) { return table.array(keys::kAlarms); });
    if (!list) {
        return unreadable();
    }
    if (list->size() > svc::kMaxAlarms) {
        return std::unexpected(
            AlarmTableFault{svc::AlarmTableError::TooMany});
    }
    auto rows = rowsOf(*list);
    const auto revision = revisionOf(*object);
    if (!rows || !revision) {
        return std::unexpected(!rows ? rows.error() : revision.error());
    }
    return AlarmTableChange{std::move(*rows), *revision};
}

// uses-cert: stamp GOLD F297-19FE-FCD1-C9D8
std::string AlarmTableCodec::render(const AlarmTableView& view)
{
    JsonBuilder body;
    body.addBool(keys::kTimeValid, JsonBool{view.local.has_value()});
    body.addText(keys::kLocalTime,
                 view.local ? writeLocalMinute(*view.local) : std::string());
    body.addSigned(alarm_keys::kRevision, view.revision);
    if (view.next) {
        body.addObject(alarm_keys::kNext, nextObject(*view.next));
    }
    JsonArrayBuilder rows;
    for (const AlarmRow& row : view.rows) {
        rows.addObject(rowObject(row));
    }
    body.addArray(keys::kAlarms, rows);
    return body.str();
}

}  // namespace api
