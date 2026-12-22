// uses-cert: stamp-file GOLD 95D4-4C74-147A-8770
/// @file
/// JSON of the playback memory and of the restore.

#include "compose/playback_health.hpp"

#include "boot/json_writer.hpp"
#include "compose/health_names.hpp"
#include "compose/word_of.hpp"

namespace compose {

// uses-cert: stamp GOLD E146-8AB6-6BF6-4583
PlaybackHealth::PlaybackHealth(const svc::IPlaybackView& view,
                               const svc::IResumeStatus& resume) noexcept
    : view_(view), resume_(resume)
{
}

// uses-cert: stamp GOLD 5E26-1812-6D1C-F9F0
boot::SectionName PlaybackHealth::name() const
{
    return boot::SectionName::fixed(kPlaybackPartName);
}

// uses-cert: stamp GOLD 1D09-9112-E8A4-9D85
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
