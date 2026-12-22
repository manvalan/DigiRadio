// uses-cert: stamp-file GOLD 444E-7D77-F901-0237
/// @file
/// JSON of the audio source.

#include "compose/source_health.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "compose/health_names.hpp"
#include "compose/word_of.hpp"

namespace compose {

// uses-cert: stamp GOLD 08A5-FB72-F50D-97BD
SourceHealth::SourceHealth(const svc::ISourceSelect& selection,
                           const StandbyLedger& standby,
                           const SourceSyncJob& sync) noexcept
    : selection_(selection), standby_(standby), sync_(sync)
{
}

// uses-cert: stamp GOLD 55C8-83B2-D25D-B947
boot::SectionName SourceHealth::name() const
{
    return boot::SectionName::fixed(kSourcePartName);
}

// uses-cert: stamp GOLD 147B-CDAE-5F98-D38D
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
