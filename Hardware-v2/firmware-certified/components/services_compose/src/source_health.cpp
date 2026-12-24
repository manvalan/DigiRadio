// uses-cert: stamp-file GOLD 8E0C-1C6C-F8CE-5B5A
/// @file
/// JSON of the audio source.

#include "compose/source_health.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "compose/health_names.hpp"
#include "compose/word_of.hpp"

namespace compose {

// uses-cert: stamp GOLD 0960-367C-9D85-3590
SourceHealth::SourceHealth(const svc::ISourceSelect& selection,
                           const StandbyLedger& standby,
                           const SourceSyncJob& sync) noexcept
    : selection_(selection), standby_(standby), sync_(sync)
{
}

// uses-cert: stamp GOLD 0E66-F986-98F2-4F50
boot::SectionName SourceHealth::name() const
{
    return boot::SectionName::fixed(kSourcePartName);
}

// uses-cert: stamp GOLD 5004-1C16-7C28-A129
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
