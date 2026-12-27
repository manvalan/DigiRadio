// uses-cert: stamp-file GOLD 7346-11AB-68FA-A0B6
/// @file
/// Worst cases of the parts of "services", declared from their fields and
/// their longest words, and of the group main builds over them.

#include <array>
#include <cstdint>
#include <limits>
#include <span>

#include "boot/group_health_section.hpp"
#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "compose/health_names.hpp"
#include "dsp_ports/sound_health_constants.hpp"
#include "svc/sleep_constants.hpp"
#include "svc/station_constants.hpp"
#include "svc_shell/clock_health_constants.hpp"
#include "svc_shell/services_shell_constants.hpp"
#include "worst_cases.hpp"

namespace health_worst {

namespace {

/// "stations": the longest list and migration, the most stations and the
/// most entries skipped.
// uses-cert: stamp GOLD 9EA1-FE47-9F6E-521F
WorstCase stationsPart()
{
    boot::JsonObjectBuilder json;
    json.addText(compose::kListField, longestWord(compose::kListWords));
    json.addNumber(compose::kCountField, svc::kMaxStations);
    json.addText(compose::kMigrationField,
                 longestWord(compose::kMigrationWords));
    json.addNumber(compose::kSkippedField,
                   std::numeric_limits<std::uint8_t>::max());
    return {compose::kStationsPartName, json.str()};
}

/// "playback": the longest load, write and stage of the resume.
// uses-cert: stamp GOLD 7E24-CC71-E257-D274
WorstCase playbackPart()
{
    boot::JsonObjectBuilder json;
    json.addText(compose::kLoadField, longestWord(compose::kLoadWords));
    json.addText(compose::kWriteField, longestWord(compose::kWriteWords));
    json.addText(compose::kResumeField, longestWord(compose::kResumeWords));
    return {compose::kPlaybackPartName, json.str()};
}

/// "source": the longest source and route, not held in standby.
// uses-cert: stamp GOLD A9C9-EBA9-0EDB-3BD4
WorstCase sourcePart()
{
    boot::JsonObjectBuilder json;
    json.addText(compose::kNowField, longestWord(compose::kSourceWords));
    json.addLiteral(compose::kStandbyField, boot::kJsonFalse);
    json.addText(compose::kRouteField, longestWord(compose::kRouteWords));
    return {compose::kSourcePartName, json.str()};
}

/// "sound": the longest load, write and records.
// uses-cert: stamp GOLD C79F-F4CC-0CEA-C885
WorstCase soundPart()
{
    using namespace dsp_ports;
    boot::JsonObjectBuilder json;
    json.addText(kSoundLoadField, longestWord(kStoredWords));
    json.addText(kSoundWriteField, longestWord(kActiveWriteWords));
    json.addText(kSoundRecordsField, longestWord(kStoredWords));
    return {kSoundPartName, json.str()};
}

/// "clock": the longest state, source and SNTP state, the oldest age and
/// the most invalid times shown.
// uses-cert: stamp GOLD C143-113A-E060-FFEA
WorstCase clockPart()
{
    using namespace svc_shell;
    boot::JsonObjectBuilder json;
    json.addText(kClockStateField, longestWord(kClockStateWords));
    json.addText(kClockSourceField, longestWord(kClockSourceWords));
    json.addNumber(kClockAgeField,
                   static_cast<std::uint64_t>(kMaxShownAgeSeconds));
    json.addText(kClockSntpField, longestWord(kSntpStateWords));
    json.addNumber(kClockInvalidField, kMaxShownInvalidTimes);
    return {kClockPartName, json.str()};
}

/// "sleep": the longest phase, the time left of the longest sleep and the
/// most failures shown.
// uses-cert: stamp GOLD 483E-89F6-0B2C-676B
WorstCase sleepPart()
{
    using namespace svc_shell;
    boot::JsonObjectBuilder json;
    json.addText(kSleepPhaseField, longestWord(svc::kSleepPhaseTokens));
    json.addNumber(kSleepLeftField,
                   static_cast<std::uint64_t>(
                       core::convertTo<core::s>(svc::kMaxSleep).value()));
    json.addNumber(kSleepFailuresField, kSleepFailuresShown);
    return {kSleepPartName, json.str()};
}

}  // namespace

// uses-cert: stamp GOLD E62B-295A-EB4F-1F3D
std::vector<WorstCase> worstServicesParts()
{
    // In the order main gives them to the group (main/services_wiring.cpp).
    return {stationsPart(), playbackPart(), sourcePart(),
            soundPart(),    clockPart(),    sleepPart()};
}

// uses-cert: stamp GOLD 5E09-9709-E2B8-F6AF
WorstCase worstServices()
{
    const std::vector<WorstCase> worst = worstServicesParts();
    const std::vector<DeclaredSection> parts(worst.begin(), worst.end());
    std::vector<const boot::IHealthSection*> list;
    for (const DeclaredSection& part : parts) {
        list.push_back(&part);
    }
    const auto group = boot::GroupHealthSection::make(
        boot::SectionName::fixed("services"), list);
    if (!group.has_value()) {
        return {"services", std::nullopt};
    }
    return {"services", textOf(group->renderValue())};
}

}  // namespace health_worst
