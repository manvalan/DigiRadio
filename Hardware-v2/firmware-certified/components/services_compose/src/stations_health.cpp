// uses-cert: stamp-file GOLD A999-68AE-AD0E-9F96
/// @file
/// JSON of the station list.

#include "compose/stations_health.hpp"

#include "boot/json_writer.hpp"
#include "compose/health_names.hpp"
#include "compose/word_of.hpp"

namespace compose {

// uses-cert: stamp GOLD 12EA-E4AA-CFF5-D20D
StationsHealth::StationsHealth(const svc::IStationStore& stations,
                               const svc::IMigrationStatus& migration,
                               const StationLoadWatch& watch) noexcept
    : stations_(stations), migration_(migration), watch_(watch)
{
}

// uses-cert: stamp GOLD CE1E-0ED0-0286-F8C7
boot::SectionName StationsHealth::name() const
{
    return boot::SectionName::fixed(kStationsPartName);
}

// uses-cert: stamp GOLD 7343-A03A-C9F9-F757
std::optional<boot::SectionValue> StationsHealth::renderValue() const
{
    // Before it is settled the services task may still be writing the list.
    const bool settled = watch_.settled();
    const auto condition = settled ? stations_.condition()
                                   : svc::StationListCondition::NotLoaded;
    const svc::LegacyImportReport report = migration_.report();
    boot::JsonObjectBuilder json;
    json.addText(kListField, wordOf(kListWords, condition));
    json.addNumber(kCountField, settled ? stations_.list().size() : 0);
    json.addText(kMigrationField, wordOf(kMigrationWords, report.outcome));
    json.addNumber(kSkippedField, report.skipped);
    return boot::sectionValueOrNone(json.str());
}

}  // namespace compose
