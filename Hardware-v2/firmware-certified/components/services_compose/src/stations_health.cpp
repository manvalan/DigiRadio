// uses-cert: stamp-file GOLD D2B1-89B1-B0E1-C720
/// @file
/// JSON of the station list.

#include "compose/stations_health.hpp"

#include "boot/json_writer.hpp"
#include "compose/health_names.hpp"
#include "compose/word_of.hpp"

namespace compose {

// uses-cert: stamp GOLD B1A4-387B-66C6-7BC4
StationsHealth::StationsHealth(const svc::IStationStore& stations,
                               const svc::IMigrationStatus& migration,
                               const StationLoadWatch& watch) noexcept
    : stations_(stations), migration_(migration), watch_(watch)
{
}

// uses-cert: stamp GOLD F9DC-CC81-29CB-C9BB
boot::SectionName StationsHealth::name() const
{
    return boot::SectionName::fixed(kStationsPartName);
}

// uses-cert: stamp GOLD EFD2-39CA-1B17-6812
std::optional<std::string> StationsHealth::renderValue() const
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
    return json.str();
}

}  // namespace compose
