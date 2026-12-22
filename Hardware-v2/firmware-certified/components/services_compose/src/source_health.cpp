// uses-cert: stamp-file GOLD 4C73-DD94-0104-92EF
/// @file
/// JSON of the audio source.

#include "compose/source_health.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "compose/health_names.hpp"
#include "compose/word_of.hpp"

namespace compose {

// uses-cert: stamp GOLD DE74-AB97-532C-CD11
SourceHealth::SourceHealth(const svc::ISourceSelect& selection,
                           const StandbyLedger& standby,
                           const SourceSyncJob& sync) noexcept
    : selection_(selection), standby_(standby), sync_(sync)
{
}

// uses-cert: stamp GOLD 8FD1-46E6-D694-84BF
std::string_view SourceHealth::name() const { return kSourcePartName; }

// uses-cert: stamp GOLD 5AD8-D79E-A9F5-FDD2
std::optional<std::string> SourceHealth::renderValue() const
{
    boot::JsonObjectBuilder json;
    json.addText(kNowField, wordOf(kSourceWords, selection_.current()));
    json.addLiteral(kStandbyField,
                    standby_.held() ? boot::kJsonTrue : boot::kJsonFalse);
    json.addText(kRouteField, wordOf(kRouteWords, sync_.route()));
    return json.str();
}

}  // namespace compose
