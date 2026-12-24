// uses-cert: stamp-file GOLD D4BC-27D5-45DB-23B1
/// @file
/// JSON of the playback memory and of the restore.

#include "compose/playback_health.hpp"

#include "boot/json_writer.hpp"
#include "compose/health_names.hpp"
#include "compose/word_of.hpp"

namespace compose {

// uses-cert: stamp GOLD 3CF1-7E66-DCF3-2654
PlaybackHealth::PlaybackHealth(const svc::IPlaybackView& view,
                               const svc::IResumeStatus& resume) noexcept
    : view_(view), resume_(resume)
{
}

// uses-cert: stamp GOLD 8557-2917-3AAD-81B8
boot::SectionName PlaybackHealth::name() const
{
    return boot::SectionName::fixed(kPlaybackPartName);
}

// uses-cert: stamp GOLD B092-DEF1-F160-F84A
std::optional<boot::SectionValue> PlaybackHealth::renderValue() const
{
    const svc::PlaybackStatus status = view_.status();
    boot::JsonObjectBuilder json;
    json.addText(kLoadField, wordOf(kLoadWords, status.load));
    json.addText(kWriteField, wordOf(kWriteWords, status.write));
    json.addText(kResumeField, wordOf(kResumeWords, resume_.stage()));
    return boot::sectionValueOrNone(json.str());
}

}  // namespace compose
