// uses-cert: stamp-file GOLD 358F-9C4D-6D23-39AC
/// @file
/// JSON of the station list.

#include "compose/stations_health.hpp"

#include "boot/json_writer.hpp"
#include "compose/health_names.hpp"
#include "compose/word_of.hpp"

namespace compose {

// uses-cert: stamp GOLD 97A3-9AB2-67F9-C83E
StationsHealth::StationsHealth(const svc::IStationStore& stations,
                               const svc::IMigrationStatus& migration,
                               const StationLoadWatch& watch) noexcept
    : stations_(stations), migration_(migration), watch_(watch)
{
}

// uses-cert: stamp GOLD 97ED-8CAE-CEE9-CF88
std::string_view StationsHealth::name() const { return kStationsPartName; }

// uses-cert: stamp GOLD C53D-3670-4AE2-E5C4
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
