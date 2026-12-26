// uses-cert: stamp-file GOLD 3B72-DA2A-B58D-BF05
/// @file
/// The alarm table route: gate, body, resolution of the presets, store.

#include "api/alarm_table_endpoint.hpp"

#include <algorithm>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include "api/endpoint_answers.hpp"
#include "svc/station_index.hpp"

namespace api {

namespace {

using commands::CommandId;

/// The alarm of a row, its preset taken from the station list.
// uses-cert: stamp GOLD 8F53-8BCA-F089-F859
std::expected<svc::Alarm, AlarmTableFault> alarmOf(
    const AlarmRow& row, std::span<const svc::Station> stations)
{
    svc::AlarmSpec spec{row.action, row.state, row.time, std::nullopt,
                        row.sound};
    if (row.preset) {
        const auto target = svc::StationIndex::targetAt(stations, *row.preset);
        if (!target) {
            return std::unexpected(AlarmTableFault{target.error()});
        }
        spec.station = *target;
    }
    return svc::Alarm::create(spec).transform_error(
        [](svc::AlarmError error) { return AlarmTableFault{error}; });
}

/// The alarms of the rows, or the refusal of the first bad one.
// uses-cert: stamp GOLD 7A4F-D86E-147A-4A4F
std::expected<std::vector<svc::Alarm>, AlarmTableFault> alarmsOf(
    std::span<const AlarmRow> rows, std::span<const svc::Station> stations)
{
    std::vector<svc::Alarm> alarms;
    for (const AlarmRow& row : rows) {
        const auto alarm = alarmOf(row, stations);
        if (!alarm) {
            return std::unexpected(alarm.error());
        }
        alarms.push_back(*alarm);
    }
    return alarms;
}

/// The row of a saved alarm; no preset once its station left the list.
// uses-cert: stamp GOLD 597B-BABC-8976-BE30
AlarmRow rowOf(const svc::Alarm& alarm,
               std::span<const svc::Station> stations)
{
    const svc::AlarmSpec& spec = alarm.spec();
    const auto preset =
        spec.station.and_then([stations](const svc::TuneTarget& target) {
            return svc::StationIndex::positionOf(stations, target);
        });
    return {spec.state, spec.action, spec.time, preset, spec.sound};
}

/// The rows of the table, first to last.
// uses-cert: stamp GOLD 525E-708B-A560-A5A1
std::vector<AlarmRow> rowsOf(const svc::AlarmSchedule& schedule,
                             std::span<const svc::Station> stations)
{
    std::vector<AlarmRow> rows;
    for (const svc::AlarmEntry& entry : schedule.entries()) {
        rows.push_back(rowOf(entry.alarm, stations));
    }
    return rows;
}

/// The alarm that fires first after the minute, and its row.
// uses-cert: stamp GOLD 5FF3-EAF5-2461-8469
std::optional<NextAlarmView> nextOf(const svc::AlarmSchedule& schedule,
                                    const LocalMinute& local)
{
    const svc::LocalStamp now = svc::LocalStamp::of(
        svc::LocalDay{local.date}, local.hour, local.minute);
    const auto due = schedule.next(now);
    if (!due) {
        return std::nullopt;
    }
    const auto& entries = schedule.entries();
    const auto row = std::ranges::find(entries, due->id, &svc::AlarmEntry::id);
    const auto wait =
        due->alarm.timeUntil(now.time()).value_or(core::Delay<core::s>{0});
    return NextAlarmView{static_cast<std::size_t>(row - entries.begin()),
                         core::truncateTo<svc::minute>(wait)};
}

}  // namespace

// uses-cert: stamp GOLD C62A-BED5-8DEB-7B51
boot::HttpResponse AlarmTableEndpoint::handle(
    const boot::HttpRequest& request)
{
    // Any other method goes to write, whose route turns it away.
    const bool reading = request.method == boot::HttpMethod::Get;
    return reading ? read(request) : write(request);
}

// uses-cert: stamp GOLD D22B-B3E5-E666-6986
boot::HttpResponse AlarmTableEndpoint::read(
    const boot::HttpRequest& request) const
{
    const Route route{boot::HttpMethod::Get, CommandId::TimerRead};
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    return table();
}

// uses-cert: stamp GOLD 383C-B2A4-0FD7-D485
boot::HttpResponse AlarmTableEndpoint::write(const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Put, CommandId::TimerWrite};
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    if (request.body.empty()) {
        return alarmFaultResponse(AlarmRequestFault::EmptyBody);
    }
    if (const auto done = store(request.body); !done) {
        return alarmFaultResponse(done.error());
    }
    return table();
}

// uses-cert: stamp GOLD 78F9-3588-83D9-2CAB
std::expected<void, AlarmTableFault> AlarmTableEndpoint::store(
    std::string_view body)
{
    const auto wanted = AlarmTableCodec::parse(body);
    if (!wanted) {
        return std::unexpected(wanted.error());
    }
    return change(*wanted);
}

// uses-cert: stamp GOLD 5233-4FF7-D239-1554
std::expected<void, AlarmTableFault> AlarmTableEndpoint::change(
    const AlarmTableChange& wanted)
{
    const std::scoped_lock lock(writing_);
    if (const auto admitted = admit(wanted); !admitted) {
        return admitted;
    }
    const auto alarms = alarmsOf(wanted.rows, ports_.stations.list());
    if (!alarms) {
        return std::unexpected(alarms.error());
    }
    if (!ports_.alarms.replaceAll(*alarms)) {
        return std::unexpected(
            AlarmTableFault{AlarmRequestFault::PersistFailed});
    }
    ++revision_;
    return {};
}

// uses-cert: stamp GOLD 3525-0AD8-6A73-6852
std::expected<void, AlarmTableFault> AlarmTableEndpoint::admit(
    const AlarmTableChange& wanted) const
{
    if (wanted.revision && *wanted.revision != revision_.load()) {
        return std::unexpected(AlarmTableFault{AlarmRequestFault::Changed});
    }
    if (ports_.stations.condition() != svc::StationListCondition::Loaded) {
        return std::unexpected(
            AlarmTableFault{svc::AlarmTableError::ListNotLoaded});
    }
    return {};
}

// uses-cert: stamp GOLD 2F46-AFC2-10EA-17B7
boot::HttpResponse AlarmTableEndpoint::table() const
{
    // The revision before the rows: a PUT ending in between pairs new rows
    // with the old revision, which costs a safe 409, never a lost change.
    const std::int64_t revision = revision_.load();
    const auto utc = ports_.clock.utc(ports_.time.now());
    const svc::AlarmSchedule schedule = ports_.alarms.snapshot();
    AlarmTableView view{std::nullopt, revision, std::nullopt,
                        rowsOf(schedule, ports_.stations.list())};
    if (utc) {
        view.local = romeMinuteOf(*utc);
        view.next = nextOf(schedule, *view.local);
    }
    return okResponse(AlarmTableCodec::render(view));
}

}  // namespace api
