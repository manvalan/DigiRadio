// uses-cert: stamp-file GOLD 247A-2B55-FA65-93DD
/// @file
/// JSON of the station list.

#include "compose/stations_health.hpp"

#include "boot/json_writer.hpp"
#include "compose/health_names.hpp"
#include "compose/word_of.hpp"

namespace compose {

// uses-cert: stamp GOLD 1EC7-CD21-0C82-FF67
StationsHealth::StationsHealth(const svc::IStationStore& stations,
                               const svc::IMigrationStatus& migration,
                               const StationLoadWatch& watch) noexcept
    : stations_(stations), migration_(migration), watch_(watch)
{
}

// uses-cert: stamp GOLD 7561-D356-60DD-7572
boot::SectionName StationsHealth::name() const
{
    return boot::SectionName::fixed(kStationsPartName);
}

// uses-cert: stamp GOLD 76B3-A3B2-F757-2A6C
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
