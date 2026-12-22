// uses-cert: stamp-file GOLD 4E04-4425-1A49-7C71
/// @file
/// JSON of the playback memory and of the restore.

#include "compose/playback_health.hpp"

#include "boot/json_writer.hpp"
#include "compose/health_names.hpp"
#include "compose/word_of.hpp"

namespace compose {

// uses-cert: stamp GOLD BAF7-2300-DAC4-3114
PlaybackHealth::PlaybackHealth(const svc::IPlaybackView& view,
                               const svc::IResumeStatus& resume) noexcept
    : view_(view), resume_(resume)
{
}

// uses-cert: stamp GOLD 1CAD-3915-0C93-D4F4
std::string_view PlaybackHealth::name() const { return kPlaybackPartName; }

// uses-cert: stamp GOLD 204C-C558-6025-4EA0
std::optional<std::string> PlaybackHealth::renderValue() const
{
    const svc::PlaybackStatus status = view_.status();
    boot::JsonObjectBuilder json;
    json.addText(kLoadField, wordOf(kLoadWords, status.load));
    json.addText(kWriteField, wordOf(kWriteWords, status.write));
    json.addText(kResumeField, wordOf(kResumeWords, resume_.stage()));
    return json.str();
}

}  // namespace compose
