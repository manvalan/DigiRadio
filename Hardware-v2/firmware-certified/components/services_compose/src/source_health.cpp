// uses-cert: stamp-file GOLD 5B80-0AA4-33B9-5606
/// @file
/// JSON of the audio source.

#include "compose/source_health.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "compose/health_names.hpp"
#include "compose/word_of.hpp"

namespace compose {

// uses-cert: stamp GOLD 145E-AF4A-E6AA-E55E
SourceHealth::SourceHealth(const svc::ISourceSelect& selection,
                           const StandbyLedger& standby,
                           const SourceSyncJob& sync) noexcept
    : selection_(selection), standby_(standby), sync_(sync)
{
}

// uses-cert: stamp GOLD 0F55-5786-E75F-76A0
boot::SectionName SourceHealth::name() const
{
    return boot::SectionName::fixed(kSourcePartName);
}

// uses-cert: stamp GOLD 6318-0EE9-B50F-2857
std::optional<boot::SectionValue> SourceHealth::renderValue() const
{
    boot::JsonObjectBuilder json;
    json.addText(kNowField, wordOf(kSourceWords, selection_.current()));
    json.addLiteral(kStandbyField,
                    standby_.held() ? boot::kJsonTrue : boot::kJsonFalse);
    json.addText(kRouteField, wordOf(kRouteWords, sync_.route()));
    return boot::sectionValueOrNone(json.str());
}

}  // namespace compose
